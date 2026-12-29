#pragma once

#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include "AnalysisData.h"

namespace kameeh::dsp
{

class KeyDetector
{
public:
    static constexpr float kBandpassLowHz  = 80.0f;
    static constexpr float kBandpassHighHz = 4000.0f;
    static constexpr float kNoiseGateDbFs  = -45.0f;
    static constexpr int   kFftOrder       = 13;            // 8192 samples
    static constexpr int   kFftSize        = 1 << kFftOrder;
    static constexpr int   kHopSize        = kFftSize / 2;  // 50% hop overlap

    static KeyResult detectKey (const float* monoSamples,
                                int numSamples,
                                double sampleRate,
                                const std::atomic<bool>* cancelFlag = nullptr);

    static KeyResult buildKeyMetadata (int tonicPitchClass, bool isMinor, double confidence = 1.0);
};

} // namespace kameeh::dsp
