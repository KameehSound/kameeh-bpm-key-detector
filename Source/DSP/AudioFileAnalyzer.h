#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include <atomic>
#include <functional>
#include <mutex>
#include "AnalysisData.h"

namespace kameeh::dsp
{

class AudioFileAnalyzer final : private juce::Thread
{
public:
    using CompletionCallback = std::function<void (const FileAnalysisResult&)>;

    AudioFileAnalyzer();
    ~AudioFileAnalyzer() override;

    static bool isSupportedAudioFile (const juce::String& pathOrFileName);
    static juce::String getWildcardFilter() { return "*.wav;*.mp3;*.aiff;*.aif;*.flac"; }

    // Synchronous analysis entry point (used by worker thread and unit tests)
    static FileAnalysisResult analyzeFileSync (const juce::File& file,
                                               const std::atomic<bool>* cancelFlag = nullptr);

    // Non-blocking background analysis; safely cancels any previous in-flight analysis
    void startAsyncAnalysis (const juce::File& file, CompletionCallback onComplete);

    // Immediately cancels any running background analysis
    void cancelAnalysis();

    bool isAnalyzing() const noexcept { return isThreadRunning(); }

private:
    std::mutex                                  jobMutex;
    juce::File                                  pendingFile;
    CompletionCallback                          pendingCallback;
    std::shared_ptr<std::atomic<uint64_t>>      generationToken { std::make_shared<std::atomic<uint64_t>> (0) };
    std::atomic<bool>                           cancelRequested { false };

    void run() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioFileAnalyzer)
};

} // namespace kameeh::dsp
