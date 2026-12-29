#include "AudioFileAnalyzer.h"
#include "BpmDetector.h"
#include "KeyDetector.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace kameeh::dsp
{

AudioFileAnalyzer::AudioFileAnalyzer()
    : juce::Thread ("KameehFileAnalysisWorker")
{
}

AudioFileAnalyzer::~AudioFileAnalyzer()
{
    cancelAnalysis();
}

bool AudioFileAnalyzer::isSupportedAudioFile (const juce::String& pathOrFileName)
{
    const auto lower = pathOrFileName.trim().toLowerCase();
    return lower.endsWith (".wav")
        || lower.endsWith (".mp3")
        || lower.endsWith (".aiff")
        || lower.endsWith (".aif")
        || lower.endsWith (".flac");
}

FileAnalysisResult AudioFileAnalyzer::analyzeFileSync (const juce::File& file,
                                                       const std::atomic<bool>* cancelFlag)
{
    FileAnalysisResult result;
    result.fileName = file.getFileName();
    result.fullPath = file.getFullPathName();
    result.waveformPeaks.fill (0.0f);

    const auto isCancelled = [cancelFlag]() noexcept
    {
        return cancelFlag != nullptr && cancelFlag->load (std::memory_order_relaxed);
    };

    if (! file.existsAsFile())
    {
        result.errorMessage = "FILE NOT FOUND";
        return result;
    }

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats(); // Includes WAV, AIFF, FLAC, Ogg, and MP3 (JUCE_USE_MP3AUDIOFORMAT=1)

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
    {
        result.errorMessage = "INVALID AUDIO FORMAT";
        return result;
    }

    const double sampleRate = reader->sampleRate;
    const int64_t totalSamples64 = reader->lengthInSamples;

    // Cap in-memory decode to 15 minutes max for safety while supporting full songs & loops
    const int64_t maxAnalyzeSamples64 = static_cast<int64_t> (sampleRate * 900.0);
    const int totalSamples = static_cast<int> (std::min<int64_t> (totalSamples64, maxAnalyzeSamples64));
    const int numChannels  = std::max (1, std::min (8, static_cast<int> (reader->numChannels)));

    result.sampleRate      = sampleRate;
    result.durationSeconds = static_cast<double> (totalSamples64) / sampleRate;
    result.fileSpecs       = juce::String (result.durationSeconds, 1)
                             + "s // "
                             + juce::String (sampleRate / 1000.0, 1)
                             + " kHz";

    std::vector<float> monoSamples (static_cast<size_t> (totalSamples), 0.0f);
    std::array<float, kWaveformColumns> rawPeaks {};
    rawPeaks.fill (0.0f);

    constexpr int kReadChunk = 32768;
    juce::AudioBuffer<float> chunkBuffer (numChannels, kReadChunk);
    const float invCh = 1.0f / static_cast<float> (numChannels);

    for (int offset = 0; offset < totalSamples; offset += kReadChunk)
    {
        if (isCancelled())
            return result;

        const int toRead = std::min (kReadChunk, totalSamples - offset);
        chunkBuffer.clear();
        if (! reader->read (&chunkBuffer, 0, toRead, offset, true, true))
        {
            result.errorMessage = "READ ERROR";
            return result;
        }

        for (int i = 0; i < toRead; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                mono += chunkBuffer.getReadPointer (ch)[i];
            mono *= invCh;

            const int globalIdx = offset + i;
            monoSamples[static_cast<size_t> (globalIdx)] = mono;

            const size_t col = std::min (kWaveformColumns - 1,
                                         static_cast<size_t> ((static_cast<uint64_t> (globalIdx) * kWaveformColumns)
                                                              / static_cast<uint64_t> (std::max (1, totalSamples))));
            const float absVal = std::abs (mono);
            if (absVal > rawPeaks[col])
                rawPeaks[col] = absVal;
        }
    }

    if (isCancelled())
        return result;

    // Normalize waveform peaks against global track peak so both quiet and mastered files display cleanly
    const float globalMaxPeak = *std::max_element (rawPeaks.begin(), rawPeaks.end());
    if (globalMaxPeak > 1.0e-5f)
    {
        for (size_t c = 0; c < kWaveformColumns; ++c)
            result.waveformPeaks[c] = juce::jlimit (0.0f, 1.0f, rawPeaks[c] / globalMaxPeak);
    }

    // Execute BPM detection (MiniBPM, 60-190 BPM, -45 dBFS gate)
    result.detectedBpm = BpmDetector::detectBpm (monoSamples.data(),
                                                 totalSamples,
                                                 sampleRate,
                                                 cancelFlag,
                                                 BpmDetector::kDefaultMinBpm,
                                                 BpmDetector::kDefaultMaxBpm);

    if (isCancelled())
        return result;

    // Execute Key detection (80-4000 Hz bandpass, 8192 Hann FFT 50% hop, -45 dBFS gate, Krumhansl-Schmuckler)
    result.key = KeyDetector::detectKey (monoSamples.data(),
                                         totalSamples,
                                         sampleRate,
                                         cancelFlag);

    if (isCancelled())
        return result;

    result.success = true;
    return result;
}

void AudioFileAnalyzer::startAsyncAnalysis (const juce::File& file, CompletionCallback onComplete)
{
    cancelAnalysis();

    {
        std::lock_guard<std::mutex> lock (jobMutex);
        pendingFile     = file;
        pendingCallback = std::move (onComplete);
    }

    cancelRequested.store (false, std::memory_order_release);
    startThread (juce::Thread::Priority::normal);
}

void AudioFileAnalyzer::cancelAnalysis()
{
    generationToken->fetch_add (1, std::memory_order_acq_rel);
    cancelRequested.store (true, std::memory_order_release);
    signalThreadShouldExit();
    stopThread (4000);
}

void AudioFileAnalyzer::run()
{
    const auto token = generationToken;
    const uint64_t jobGen = token->load (std::memory_order_acquire);

    juce::File fileToAnalyze;
    CompletionCallback callbackCopy;
    {
        std::lock_guard<std::mutex> lock (jobMutex);
        fileToAnalyze = pendingFile;
        callbackCopy  = pendingCallback;
    }

    FileAnalysisResult res = analyzeFileSync (fileToAnalyze, &cancelRequested);

    if (threadShouldExit()
        || cancelRequested.load (std::memory_order_acquire)
        || jobGen != token->load (std::memory_order_acquire))
    {
        return;
    }

    if (callbackCopy)
    {
        juce::MessageManager::callAsync ([token, jobGen, cb = std::move (callbackCopy), result = std::move (res)]()
        {
            if (jobGen == token->load (std::memory_order_acquire))
                cb (result);
        });
    }
}

} // namespace kameeh::dsp
