#include "BpmDetector.h"
#include <MiniBpm.h>
#include <algorithm>
#include <cmath>

namespace kameeh::dsp
{

std::vector<float> BpmDetector::sumToMono (const juce::AudioBuffer<float>& buffer)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    std::vector<float> mono (static_cast<size_t> (std::max (0, numSamples)), 0.0f);
    if (numChannels <= 0 || numSamples <= 0)
        return mono;

    if (numChannels == 1)
    {
        const float* src = buffer.getReadPointer (0);
        std::copy (src, src + numSamples, mono.begin());
        return mono;
    }

    const float invCh = 1.0f / static_cast<float> (numChannels);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* src = buffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
            mono[static_cast<size_t> (i)] += src[i] * invCh;
    }

    return mono;
}

double BpmDetector::detectBpm (const float* monoSamples,
                               int numSamples,
                               double sampleRate,
                               const std::atomic<bool>* cancelFlag,
                               double minBpm,
                               double maxBpm)
{
    if (monoSamples == nullptr || numSamples <= 0 || sampleRate <= 0.0)
        return 0.0;

    const auto isCancelled = [cancelFlag]() noexcept
    {
        return cancelFlag != nullptr && cancelFlag->load (std::memory_order_relaxed);
    };

    // -45 dBFS linear RMS threshold for noise gate
    const float thresholdLinear = juce::Decibels::decibelsToGain (kNoiseGateDbFs);
    const int gateWindow = std::max (64, static_cast<int> (std::round (sampleRate * 0.020))); // 20 ms RMS blocks
    const int numBlocks  = (numSamples + gateWindow - 1) / gateWindow;

    std::vector<bool> blockOpen (static_cast<size_t> (numBlocks), false);
    int firstOpenBlock = -1;
    int lastOpenBlock  = -1;

    for (int b = 0; b < numBlocks; ++b)
    {
        if (isCancelled())
            return 0.0;

        const int start = b * gateWindow;
        const int end   = std::min (numSamples, start + gateWindow);
        const int count = end - start;

        double sumSq = 0.0;
        for (int i = start; i < end; ++i)
        {
            const double s = static_cast<double> (monoSamples[i]);
            sumSq += s * s;
        }

        const float rms = static_cast<float> (std::sqrt (sumSq / static_cast<double> ( std::max (1, count))));
        if (rms >= thresholdLinear)
        {
            blockOpen[static_cast<size_t> (b)] = true;
            if (firstOpenBlock < 0)
                firstOpenBlock = b;
            lastOpenBlock = b;
        }
    }

    if (firstOpenBlock < 0 || lastOpenBlock < firstOpenBlock)
        return 0.0;

    // Trim leading silence/noise floor and trailing < -45 dBFS reverb tail,
    // while preserving exact inter-onset sample spacing inside the active region.
    const int activeStart = firstOpenBlock * gateWindow;
    const int tailMargin  = static_cast<int> (std::round (sampleRate * 0.050));
    const int activeEnd   = std::min (numSamples, (lastOpenBlock + 1) * gateWindow + tailMargin);
    const int activeLen   = activeEnd - activeStart;

    if (activeLen < static_cast<int> (sampleRate * 0.5))
        return 0.0;

    std::vector<float> gated (static_cast<size_t> (activeLen), 0.0f);

    // Smooth ~3 ms envelope ramp on internal gate transitions to avoid artificial click transients
    const float slewCoeff = 1.0f - std::exp (-1.0f / std::max (1.0f, static_cast<float> (sampleRate * 0.003)));
    float envGain = 1.0f;

    for (int i = 0; i < activeLen; ++i)
    {
        const int srcIdx   = activeStart + i;
        const int blockIdx = std::min (numBlocks - 1, srcIdx / gateWindow);
        const float target = blockOpen[static_cast<size_t> (blockIdx)] ? 1.0f : 0.0f;

        envGain += slewCoeff * (target - envGain);
        gated[static_cast<size_t> (i)] = monoSamples[srcIdx] * envGain;
    }

    breakfastquay::MiniBPM estimator (static_cast<float> (sampleRate));
    estimator.setBPMRange (minBpm, maxBpm);

    constexpr int kChunkSize = 8192;
    for (int offset = 0; offset < activeLen; offset += kChunkSize)
    {
        if (isCancelled())
            return 0.0;

        const int chunk = std::min (kChunkSize, activeLen - offset);
        estimator.process (gated.data() + offset, chunk);
    }

    if (isCancelled())
        return 0.0;

    const double rawBpm = estimator.estimateTempo();
    if (rawBpm <= 0.0 || ! std::isfinite (rawBpm))
        return 0.0;

    return std::round (rawBpm * 10.0) / 10.0;
}

} // namespace kameeh::dsp
