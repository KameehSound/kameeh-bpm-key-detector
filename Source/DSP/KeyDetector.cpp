#include "KeyDetector.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <vector>

namespace kameeh::dsp
{

namespace
{
    // Krumhansl-Kessler / Krumhansl-Schmuckler probe-tone tonal hierarchies (C = index 0 .. B = index 11)
    constexpr std::array<double, 12> kKrumhanslMajor = {
        6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88
    };

    constexpr std::array<double, 12> kKrumhanslMinor = {
        6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17
    };

    // Standard DJ / music-theory enharmonic spellings & Camelot numbers by pitch class (0 = C .. 11 = B)
    struct PitchClassEntry
    {
        const char* majorName;
        int         majorCamelot; // B ring
        const char* minorName;
        int         minorCamelot; // A ring
    };

    constexpr std::array<PitchClassEntry, 12> kCamelotTable = {{
        { "C MAJ",  8,  "C MIN",  5  }, // 0: C
        { "Db MAJ", 3,  "C# MIN", 12 }, // 1: C#/Db
        { "D MAJ",  10, "D MIN",  7  }, // 2: D
        { "Eb MAJ", 5,  "D# MIN", 2  }, // 3: D#/Eb
        { "E MAJ",  12, "E MIN",  9  }, // 4: E
        { "F MAJ",  7,  "F MIN",  4  }, // 5: F
        { "F# MAJ", 2,  "F# MIN", 11 }, // 6: F#
        { "G MAJ",  9,  "G MIN",  6  }, // 7: G
        { "Ab MAJ", 4,  "G# MIN", 1  }, // 8: G#/Ab
        { "A MAJ",  11, "A MIN",  8  }, // 9: A
        { "Bb MAJ", 6,  "Bb MIN", 3  }, // 10: A#/Bb
        { "B MAJ",  1,  "B MIN",  10 }  // 11: B
    }};

    double pearsonCorrelation (const std::array<double, 12>& chroma,
                               const std::array<double, 12>& profile,
                               int tonicShift) noexcept
    {
        double meanC = 0.0;
        double meanP = 0.0;
        for (size_t i = 0; i < 12; ++i)
        {
            meanC += chroma[i];
            meanP += profile[i];
        }
        meanC /= 12.0;
        meanP /= 12.0;

        double num  = 0.0;
        double denC = 0.0;
        double denP = 0.0;

        for (int i = 0; i < 12; ++i)
        {
            const int profIdx = (i - tonicShift + 12) % 12;
            const double dc = chroma[static_cast<size_t> (i)] - meanC;
            const double dp = profile[static_cast<size_t> (profIdx)] - meanP;

            num  += dc * dp;
            denC += dc * dc;
            denP += dp * dp;
        }

        const double denom = std::sqrt (denC * denP);
        if (denom <= 1.0e-12)
            return -1.0;

        return num / denom;
    }
} // namespace

KeyResult KeyDetector::buildKeyMetadata (int tonicPitchClass, bool isMinor, double confidence)
{
    KeyResult res;
    const int pc = ((tonicPitchClass % 12) + 12) % 12;
    res.valid      = true;
    res.tonic      = pc;
    res.isMinor    = isMinor;
    res.confidence = confidence;

    const auto& entry = kCamelotTable[static_cast<size_t> (pc)];
    if (isMinor)
    {
        const int relMajorPc = (pc + 3) % 12;
        res.keyName     = entry.minorName;
        res.camelotCode = juce::String (entry.minorCamelot) + "A";
        res.relativeKey = kCamelotTable[static_cast<size_t> (relMajorPc)].majorName;
    }
    else
    {
        const int relMinorPc = (pc + 9) % 12;
        res.keyName     = entry.majorName;
        res.camelotCode = juce::String (entry.majorCamelot) + "B";
        res.relativeKey = kCamelotTable[static_cast<size_t> (relMinorPc)].minorName;
    }

    return res;
}

KeyResult KeyDetector::detectKey (const float* monoSamples,
                                  int numSamples,
                                  double sampleRate,
                                  const std::atomic<bool>* cancelFlag)
{
    KeyResult emptyResult;
    if (monoSamples == nullptr || numSamples <= 0 || sampleRate <= 0.0)
        return emptyResult;

    const auto isCancelled = [cancelFlag]() noexcept
    {
        return cancelFlag != nullptr && cancelFlag->load (std::memory_order_relaxed);
    };

    // 1. Band-pass filter (80 Hz - 4000 Hz) using cascaded Butterworth high-pass + low-pass IIR filters
    std::vector<float> filtered (monoSamples, monoSamples + numSamples);
    {
        const float highCut = std::min (kBandpassHighHz, static_cast<float> (sampleRate * 0.45));
        const float lowCut  = std::min (kBandpassLowHz, highCut * 0.5f);

        juce::dsp::IIR::Filter<float> hpFilter (
            juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, lowCut, 0.70710678f));
        juce::dsp::IIR::Filter<float> lpFilter (
            juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, highCut, 0.70710678f));

        juce::AudioBuffer<float> wrapBuffer;
        float* channelPtr = filtered.data();
        wrapBuffer.setDataToReferTo (&channelPtr, 1, numSamples);

        juce::dsp::AudioBlock<float> block (wrapBuffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        hpFilter.process (ctx);
        lpFilter.process (ctx);
    }

    if (isCancelled())
        return emptyResult;

    // 2. Accumulate 12-bin harmonic chromagram across 50%-overlapping 8192-sample Hann-windowed FFT frames
    juce::dsp::FFT fft (kFftOrder);
    juce::dsp::WindowingFunction<float> hannWindow (static_cast<size_t> (kFftSize),
                                                    juce::dsp::WindowingFunction<float>::hann);

    std::vector<float> fftBuffer (static_cast<size_t> (kFftSize * 2), 0.0f);
    std::array<double, 12> chromaAccumulator {};
    chromaAccumulator.fill (0.0);

    const float gateThreshold = juce::Decibels::decibelsToGain (kNoiseGateDbFs);
    const double binHz = sampleRate / static_cast<double> (kFftSize);
    const int minBin = std::max (2, static_cast<int> (std::ceil (static_cast<double> (kBandpassLowHz) / binHz)));
    const int maxBin = std::min (kFftSize / 2 - 2,
                                 static_cast<int> (std::floor (static_cast<double> (kBandpassHighHz) / binHz)));

    const float invFftNorm = 1.0f / static_cast<float> (kFftSize);
    int analyzedFrames = 0;

    const int lastStart = std::max (0, numSamples - kFftSize);
    for (int frameStart = 0; frameStart <= lastStart; frameStart += kHopSize)
    {
        if (isCancelled())
            return emptyResult;

        const int copyCount = std::min (kFftSize, numSamples - frameStart);

        // Compute frame RMS to gate out frames below -45 dBFS
        double sumSq = 0.0;
        for (int i = 0; i < copyCount; ++i)
        {
            const double s = static_cast<double> (filtered[static_cast<size_t> (frameStart + i)]);
            sumSq += s * s;
        }

        const float frameRms = static_cast<float> (std::sqrt (sumSq / static_cast<double> (std::max (1, copyCount))));
        if (frameRms < gateThreshold)
        {
            if (numSamples <= kFftSize)
                break;
            continue;
        }

        std::fill (fftBuffer.begin(), fftBuffer.end(), 0.0f);
        std::copy (filtered.begin() + frameStart,
                   filtered.begin() + frameStart + copyCount,
                   fftBuffer.begin());

        hannWindow.multiplyWithWindowingTable (fftBuffer.data(), static_cast<size_t> (kFftSize));
        fft.performFrequencyOnlyForwardTransform (fftBuffer.data(), true);

        // Parabolic spectral-peak interpolation into 12 pitch classes (eliminates octave bin-density bias)
        for (int k = minBin; k <= maxBin; ++k)
        {
            const float prevMag = fftBuffer[static_cast<size_t> (k - 1)];
            const float currMag = fftBuffer[static_cast<size_t> (k)];
            const float nextMag = fftBuffer[static_cast<size_t> (k + 1)];

            if (currMag <= 0.0f || currMag < prevMag || currMag < nextMag)
                continue;

            const float denom = prevMag - 2.0f * currMag + nextMag;
            float delta = 0.0f;
            if (std::abs (denom) > 1.0e-12f)
                delta = juce::jlimit (-0.5f, 0.5f, 0.5f * (prevMag - nextMag) / denom);

            const double peakBin  = static_cast<double> (k) + static_cast<double> (delta);
            const double peakFreq = peakBin * binHz;
            if (peakFreq < static_cast<double> (kBandpassLowHz) || peakFreq > static_cast<double> (kBandpassHighHz))
                continue;

            const float peakMagNorm = (currMag - 0.25f * (prevMag - nextMag) * delta) * invFftNorm;
            if (peakMagNorm <= 1.0e-7f)
                continue;

            const double midiNote = 69.0 + 12.0 * std::log2 (peakFreq / 440.0);
            const int nearestMidi = static_cast<int> (std::round (midiNote));
            const double detune   = midiNote - static_cast<double> (nearestMidi);

            // Gaussian tuning weight around semitone center (sigma = 0.28 semitones)
            const double tuningWeight = std::exp (-0.5 * (detune / 0.28) * (detune / 0.28));

            // Compressed harmonic energy (2/3 power balances fundamentals with chordal 3rds and 5ths)
            const double energy = std::pow (static_cast<double> (peakMagNorm), 0.67) * tuningWeight;

            const int pitchClass = ((nearestMidi % 12) + 12) % 12;
            chromaAccumulator[static_cast<size_t> (pitchClass)] += energy;
        }

        ++analyzedFrames;
        if (numSamples <= kFftSize)
            break;
    }

    if (analyzedFrames == 0)
        return emptyResult;

    // Normalize 12-pitch-class chroma vector
    const double maxChroma = *std::max_element (chromaAccumulator.begin(), chromaAccumulator.end());
    if (maxChroma <= 1.0e-12)
        return emptyResult;

    std::array<double, 12> normalizedChroma {};
    for (size_t i = 0; i < 12; ++i)
        normalizedChroma[i] = chromaAccumulator[i] / maxChroma;

    // 3. Correlate against all 24 Krumhansl-Schmuckler major & minor key profiles
    int    bestTonic   = 0;
    bool   bestIsMinor = false;
    double bestCorr    = -2.0;

    for (int tonic = 0; tonic < 12; ++tonic)
    {
        const double majCorr = pearsonCorrelation (normalizedChroma, kKrumhanslMajor, tonic);
        if (majCorr > bestCorr)
        {
            bestCorr    = majCorr;
            bestTonic   = tonic;
            bestIsMinor = false;
        }

        const double minCorr = pearsonCorrelation (normalizedChroma, kKrumhanslMinor, tonic);
        if (minCorr > bestCorr)
        {
            bestCorr    = minCorr;
            bestTonic   = tonic;
            bestIsMinor = true;
        }
    }

    return buildKeyMetadata (bestTonic, bestIsMinor, bestCorr);
}

} // namespace kameeh::dsp
