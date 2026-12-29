#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>

namespace kameeh::dsp
{

class BpmDetector
{
public:
    static constexpr double kDefaultMinBpm    = 60.0;
    static constexpr double kDefaultMaxBpm    = 190.0;
    static constexpr float  kNoiseGateDbFs    = -45.0f;

    static std::vector<float> sumToMono (const juce::AudioBuffer<float>& buffer);

    static double detectBpm (const float* monoSamples,
                             int numSamples,
                             double sampleRate,
                             const std::atomic<bool>* cancelFlag = nullptr,
                             double minBpm = kDefaultMinBpm,
                             double maxBpm = kDefaultMaxBpm);
};

} // namespace kameeh::dsp
