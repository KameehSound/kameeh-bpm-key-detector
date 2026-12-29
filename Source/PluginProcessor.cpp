#include "PluginProcessor.h"
#include "PluginEditor.h"

KameehAudioProcessor::KameehAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    setLatencySamples (0);
}

void KameehAudioProcessor::prepareToPlay (double /*sampleRate*/, int /*samplesPerBlock*/)
{
    setLatencySamples (0);
}

void KameehAudioProcessor::releaseResources()
{
}

bool KameehAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainOut != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void KameehAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Pure zero-latency audio pass-through: keep all input channels untouched,
    // and clear any unmapped surplus output channels for host safety.
    for (auto ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* KameehAudioProcessor::createEditor()
{
    return new KameehAudioProcessorEditor (*this);
}

void KameehAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("KameehState");
    state.setProperty ("mode",       static_cast<int> (analysisState.mode), nullptr);
    state.setProperty ("displayBpm", analysisState.displayBpm, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void KameehAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        const auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            const int savedMode = state.getProperty ("mode", 0);
            analysisState.mode = (savedMode == 1)
                                     ? kameeh::dsp::OperatingMode::Live
                                     : kameeh::dsp::OperatingMode::Drop;
            analysisState.displayBpm = static_cast<double> (
                state.getProperty ("displayBpm", analysisState.baseBpm));
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KameehAudioProcessor();
}
