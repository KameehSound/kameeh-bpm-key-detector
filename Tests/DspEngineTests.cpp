#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cmath>
#include <iostream>
#include <vector>

#include "DSP/AudioFileAnalyzer.h"
#include "DSP/BpmDetector.h"
#include "DSP/KeyDetector.h"

namespace
{

double midiToHz (int midiNote) noexcept
{
    return 440.0 * std::pow (2.0, (static_cast<double> (midiNote) - 69.0) / 12.0);
}

struct SyntheticTrackSpec
{
    juce::String              fileName;
    double                    bpm;
    int                       rootMidi;   // e.g. 57 = A3, 60 = C4, 66 = F#4
    bool                      isMinor;
    double                    activeSeconds;
    juce::String              expectedKey;
    juce::String              expectedCamelot;
    juce::String              expectedRelative;
};

bool writeSyntheticMusicWav (const juce::File& file,
                             const SyntheticTrackSpec& spec,
                             double sampleRate = 44100.0)
{
    // Include 0.6s leading noise floor (-56 dBFS) and 1.2s trailing quiet tail (-54 dBFS)
    // to exercise the -45 dBFS Noise Gate alongside active musical content.
    const double leadSilenceSec = 0.6;
    const double tailSilenceSec = 1.2;
    const double totalSec       = leadSilenceSec + spec.activeSeconds + tailSilenceSec;
    const int totalSamples      = static_cast<int> (std::round (totalSec * sampleRate));

    juce::AudioBuffer<float> buffer (2, totalSamples);
    buffer.clear();

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    // Deterministic LCG noise floor at -56 dBFS (~0.00158 linear)
    uint32_t rng = 0x12345678u;
    auto nextNoise = [&rng]() noexcept -> float
    {
        rng = rng * 1664525u + 1013904223u;
        const float u = static_cast<float> ((rng >> 8) & 0xFFFFu) / 32768.0f - 1.0f;
        return u * 0.0012f;
    };

    // Diatonic I - IV - V - I (or i - iv - v - i) chord intervals relative to rootMidi
    // Each chord has 4 notes: bass (root - 12) + triad (root, 3rd, 5th)
    const std::array<std::array<int, 4>, 4> minorProgression = {{
        {{ -12, 0, 3, 7 }},   // i
        {{ -7,  5, 8, 12 }},  // iv
        {{ -5,  7, 10, 14 }}, // v
        {{ -12, 0, 3, 7 }}    // i
    }};

    const std::array<std::array<int, 4>, 4> majorProgression = {{
        {{ -12, 0, 4, 7 }},   // I
        {{ -7,  5, 9, 12 }},  // IV
        {{ -5,  7, 11, 14 }}, // V
        {{ -12, 0, 4, 7 }}    // I
    }};

    const auto& prog = spec.isMinor ? minorProgression : majorProgression;
    const double beatDuration = 60.0 / spec.bpm;
    const int leadSamples     = static_cast<int> (std::round (leadSilenceSec * sampleRate));
    const int activeSamples   = static_cast<int> (std::round (spec.activeSeconds * sampleRate));

    for (int i = 0; i < totalSamples; ++i)
    {
        const float floorNoise = nextNoise();
        if (i < leadSamples || i >= leadSamples + activeSamples)
        {
            left[i]  = floorNoise;
            right[i] = floorNoise;
            continue;
        }

        const double t = static_cast<double> (i - leadSamples) / sampleRate;
        const int beatIndex   = static_cast<int> (std::floor (t / beatDuration));
        const double beatTime = t - static_cast<double> (beatIndex) * beatDuration;
        const int barIndex    = (beatIndex / 4) % 4;
        const int beatInBar   = beatIndex % 4;

        // 1. Punchy electronic kick + backbeat transient on quarter-note grid
        float drumSample = 0.0f;
        if (beatTime < 0.16)
        {
            const double kickFreq = 46.0 + 115.0 * std::exp (-beatTime * 48.0);
            const double kickEnv  = std::exp (-beatTime * 22.0);
            const double clickEnv = std::exp (-beatTime * 190.0);
            drumSample += static_cast<float> (0.34 * kickEnv * std::sin (juce::MathConstants<double>::twoPi * kickFreq * beatTime));
            drumSample += static_cast<float> (0.18 * clickEnv * std::sin (juce::MathConstants<double>::twoPi * 950.0 * beatTime));
        }

        // Backbeat snare transient on beats 2 & 4 (beatInBar == 1 or 3)
        if ((beatInBar == 1 || beatInBar == 3) && beatTime < 0.14)
        {
            const float snareEnv = static_cast<float> (std::exp (-beatTime * 28.0));
            drumSample += snareEnv * nextNoise() * 95.0f;
        }

        // 2. Rhythmic harmonic synth/piano chord hits (rich harmonics 1x, 2x, 3x)
        const auto& chord = prog[static_cast<size_t> (barIndex)];
        const double attack  = std::min (1.0, beatTime / 0.008);
        const double chordEnv = attack * (0.35 + 0.65 * std::exp (-beatTime * 3.8));

        double chordL = 0.0;
        double chordR = 0.0;
        for (size_t n = 0; n < chord.size(); ++n)
        {
            const double freq = midiToHz (spec.rootMidi + chord[n]);
            const double w    = juce::MathConstants<double>::twoPi * freq * t;
            const double noteSig = 0.62 * std::sin (w)
                                 + 0.25 * std::sin (2.0 * w)
                                 + 0.13 * std::sin (3.0 * w);
            const double pan = (n % 2 == 0) ? 0.92 : 1.08;
            chordL += noteSig * (2.0 - pan);
            chordR += noteSig * pan;
        }

        // 3. Out-of-band stress signals (35 Hz sub rumble & 7.8 kHz cymbal shimmer)
        // to verify KeyDetector's 80-4000 Hz bandpass rejection
        const float subRumble    = static_cast<float> (0.06 * std::sin (juce::MathConstants<double>::twoPi * 35.0 * t));
        const float highShimmer  = static_cast<float> (0.04 * std::sin (juce::MathConstants<double>::twoPi * 7800.0 * t));

        const float outL = floorNoise + drumSample + subRumble + highShimmer
                         + static_cast<float> (0.14 * chordEnv * chordL);
        const float outR = floorNoise + drumSample + subRumble + highShimmer
                         + static_cast<float> (0.14 * chordEnv * chordR);

        left[i]  = juce::jlimit (-0.98f, 0.98f, outL);
        right[i] = juce::jlimit (-0.98f, 0.98f, outR);
    }

    if (file.existsAsFile())
        file.deleteFile();

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::OutputStream> outStream (file.createOutputStream());
    if (outStream == nullptr)
        return false;

    const auto opts = juce::AudioFormatWriterOptions{}
                          .withSampleRate (sampleRate)
                          .withNumChannels (2)
                          .withBitsPerSample (16);
    std::unique_ptr<juce::AudioFormatWriter> writer (wavFormat.createWriterFor (outStream, opts));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, totalSamples);
}

bool writeQuietNoiseWav (const juce::File& file, double sampleRate = 44100.0)
{
    const int totalSamples = static_cast<int> (sampleRate * 4.0);
    juce::AudioBuffer<float> buffer (1, totalSamples);
    float* ch = buffer.getWritePointer (0);

    // -55 dBFS noise (below -45 dBFS gate threshold)
    uint32_t rng = 0xCAFEBABEu;
    for (int i = 0; i < totalSamples; ++i)
    {
        rng = rng * 1664525u + 1013904223u;
        const float u = static_cast<float> ((rng >> 8) & 0xFFFFu) / 32768.0f - 1.0f;
        ch[i] = u * 0.0014f;
    }

    if (file.existsAsFile())
        file.deleteFile();

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::OutputStream> outStream (file.createOutputStream());
    if (outStream == nullptr)
        return false;

    const auto opts = juce::AudioFormatWriterOptions{}
                          .withSampleRate (sampleRate)
                          .withNumChannels (1)
                          .withBitsPerSample (16);
    std::unique_ptr<juce::AudioFormatWriter> writer (wavFormat.createWriterFor (outStream, opts));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, totalSamples);
}

} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const juce::File tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                   .getChildFile ("kameeh_dsp_tests");
    tempDir.createDirectory();

    const std::vector<SyntheticTrackSpec> testCases = {
        { "test_120bpm_amin.wav",   120.0, 57, true,  16.0, "A MIN",  "8A", "C MAJ"  },
        { "test_140bpm_cmaj.wav",   140.0, 60, false, 16.0, "C MAJ",  "8B", "A MIN"  },
        { "test_128bpm_fsmaj.wav",  128.0, 66, false, 16.0, "F# MAJ", "2B", "D# MIN" }
    };

    int failures = 0;
    std::cout << "============================================================\n";
    std::cout << " KAMEEH // BPM & KEY DETECTOR - PHASE 2 DSP ENGINE TESTS\n";
    std::cout << "============================================================\n";

    for (const auto& tc : testCases)
    {
        const juce::File wavFile = tempDir.getChildFile (tc.fileName);
        if (! writeSyntheticMusicWav (wavFile, tc))
        {
            std::cerr << "[FAIL] Could not synthesize WAV: " << tc.fileName << "\n";
            ++failures;
            continue;
        }

        const auto res = kameeh::dsp::AudioFileAnalyzer::analyzeFileSync (wavFile);
        const double bpmError = std::abs (res.detectedBpm - tc.bpm);
        const float maxWavePeak = *std::max_element (res.waveformPeaks.begin(), res.waveformPeaks.end());

        const bool bpmOk      = res.success && (bpmError <= 0.5);
        const bool keyOk      = res.key.valid && (res.key.keyName == tc.expectedKey);
        const bool camelotOk  = (res.key.camelotCode == tc.expectedCamelot);
        const bool relativeOk = (res.key.relativeKey == tc.expectedRelative);
        const bool waveOk     = (maxWavePeak > 0.9f);

        const bool allOk = bpmOk && keyOk && camelotOk && relativeOk && waveOk;
        if (! allOk)
            ++failures;

        std::cout << (allOk ? "[PASS] " : "[FAIL] ") << tc.fileName.toStdString() << "\n"
                  << "       Specs    : " << res.fileSpecs.toStdString() << "\n"
                  << "       BPM      : detected=" << juce::String (res.detectedBpm, 1).toStdString()
                  << " (expected=" << juce::String (tc.bpm, 1).toStdString() << ")\n"
                  << "       Key      : detected=" << res.key.keyName.toStdString()
                  << " [" << res.key.camelotCode.toStdString() << "]"
                  << " | RELATIVE: " << res.key.relativeKey.toStdString()
                  << " (r=" << juce::String (res.key.confidence, 3).toStdString() << ")\n"
                  << "       Expected : " << tc.expectedKey.toStdString()
                  << " [" << tc.expectedCamelot.toStdString() << "]"
                  << " | RELATIVE: " << tc.expectedRelative.toStdString() << "\n";
    }

    // Test 4: -45 dBFS Noise Gate verification on sub-threshold (-55 dBFS) audio
    {
        const juce::File quietWav = tempDir.getChildFile ("test_below_gate_minus55dbfs.wav");
        writeQuietNoiseWav (quietWav);
        const auto res = kameeh::dsp::AudioFileAnalyzer::analyzeFileSync (quietWav);
        const bool gateOk = juce::approximatelyEqual (res.detectedBpm, 0.0) && (! res.key.valid);
        if (! gateOk)
            ++failures;

        std::cout << (gateOk ? "[PASS] " : "[FAIL] ")
                  << "Noise Gate (-45 dBFS) correctly ignored -55 dBFS noise floor (BPM="
                  << res.detectedBpm << ", KeyValid=" << (res.key.valid ? "true" : "false") << ")\n";
    }

    // Test 5: Immediate thread-safe cancellation verification
    {
        const juce::File wavFile = tempDir.getChildFile (testCases.front().fileName);
        std::atomic<bool> cancelNow { true };
        const auto cancelledRes = kameeh::dsp::AudioFileAnalyzer::analyzeFileSync (wavFile, &cancelNow);
        const bool cancelOk = (! cancelledRes.success);
        if (! cancelOk)
            ++failures;

        std::cout << (cancelOk ? "[PASS] " : "[FAIL] ")
                  << "Atomic cancellation cleanly aborted in-flight file analysis\n";
    }

    tempDir.deleteRecursively();

    std::cout << "============================================================\n";
    if (failures == 0)
    {
        std::cout << " ALL PHASE 2 DSP TESTS PASSED (0 failures)\n";
        std::cout << "============================================================\n";
        return 0;
    }

    std::cerr << " DSP TESTS FAILED (" << failures << " failure(s))\n";
    std::cout << "============================================================\n";
    return 1;
}
