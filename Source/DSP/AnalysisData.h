#pragma once

#include <juce_core/juce_core.h>
#include <array>

namespace kameeh::dsp
{

static constexpr size_t kWaveformColumns = 196;

enum class OperatingMode
{
    Drop = 0,
    Live = 1
};

enum class AnalysisStatus
{
    Idle = 0,
    Analyzing,
    Ready,
    Error
};

struct KeyResult
{
    bool         valid       { false };
    int          tonic       { -1 };   // 0 = C .. 11 = B
    bool         isMinor     { true };
    double       confidence  { 0.0 };  // Pearson r correlation [-1..1]
    juce::String keyName     { "---" };
    juce::String camelotCode { "--" };
    juce::String relativeKey { "---" };
};

struct FileAnalysisResult
{
    bool         success         { false };
    juce::String errorMessage;

    juce::String fileName;
    juce::String fullPath;
    double       durationSeconds { 0.0 };
    double       sampleRate      { 0.0 };
    juce::String fileSpecs;

    double       detectedBpm     { 0.0 };
    KeyResult    key;

    std::array<float, kWaveformColumns> waveformPeaks {};
};

struct AnalysisState
{
    OperatingMode  mode       { OperatingMode::Drop };
    AnalysisStatus status     { AnalysisStatus::Idle };

    bool   hasResult  { false };
    double baseBpm    { 0.0 };
    double displayBpm { 0.0 };
    bool   bpmLocked  { false };

    juce::String keyName     { "---" };
    juce::String camelotCode { "--" };
    juce::String relativeKey { "---" };

    juce::String fileName;
    juce::String fileSpecs;

    std::array<float, kWaveformColumns> waveformPeaks {};

    void clearToIdle() noexcept
    {
        status      = AnalysisStatus::Idle;
        hasResult   = false;
        baseBpm     = 0.0;
        displayBpm  = 0.0;
        bpmLocked   = false;
        keyName     = "---";
        camelotCode = "--";
        relativeKey = "---";
        fileName.clear();
        fileSpecs.clear();
        waveformPeaks.fill (0.0f);
    }

    void applyResult (const FileAnalysisResult& res)
    {
        if (! res.success)
        {
            clearToIdle();
            status    = AnalysisStatus::Error;
            fileName  = res.fileName;
            fileSpecs = res.errorMessage.isNotEmpty() ? res.errorMessage : "UNSUPPORTED AUDIO";
            return;
        }

        status        = AnalysisStatus::Ready;
        hasResult     = res.detectedBpm > 0.0 || res.key.valid;
        baseBpm       = res.detectedBpm;
        displayBpm    = res.detectedBpm;
        bpmLocked     = (res.detectedBpm > 0.0);

        keyName       = res.key.valid ? res.key.keyName     : "---";
        camelotCode   = res.key.valid ? res.key.camelotCode : "--";
        relativeKey   = res.key.valid ? res.key.relativeKey : "---";

        fileName      = res.fileName;
        fileSpecs     = res.fileSpecs;
        waveformPeaks = res.waveformPeaks;
    }
};

} // namespace kameeh::dsp
