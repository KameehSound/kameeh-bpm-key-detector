#pragma once

#include <juce_core/juce_core.h>

namespace kameeh::dsp
{

enum class OperatingMode
{
    Drop = 0,
    Live = 1
};

struct AnalysisState
{
    OperatingMode mode { OperatingMode::Drop };

    double baseBpm     { 128.0 };
    double displayBpm  { 128.0 };
    bool   bpmLocked   { true };

    juce::String keyName     { "A MIN" };
    juce::String camelotCode { "8A" };
    juce::String relativeKey { "C MAJ" };

    juce::String fileName    { "loop_128_synth_am.wav" };
    juce::String fileSpecs   { "12.4s // 44.1 kHz" };

    void resetToDefaults() noexcept
    {
        displayBpm = baseBpm;
        bpmLocked  = true;
    }
};

} // namespace kameeh::dsp
