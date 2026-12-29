#include "PluginProcessor.h"
#include "PluginEditor.h"

KameehAudioProcessor::KameehAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    setLatencySamples (0);
    analysisState.clearToIdle();
}

KameehAudioProcessor::~KameehAudioProcessor()
{
    aliveFlag->store (false, std::memory_order_release);
    fileAnalyzer.cancelAnalysis();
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

void KameehAudioProcessor::analyzeAudioFile (const juce::File& file)
{
    analysisState.mode      = kameeh::dsp::OperatingMode::Drop;
    analysisState.status    = kameeh::dsp::AnalysisStatus::Analyzing;
    analysisState.bpmLocked = false;
    analysisState.fileName  = file.getFileName();
    analysisState.fileSpecs = "ANALYZING AUDIO...";
    sendChangeMessage();

    auto alive = aliveFlag;
    fileAnalyzer.startAsyncAnalysis (file, [this, alive] (const kameeh::dsp::FileAnalysisResult& result)
    {
        if (! alive->load (std::memory_order_acquire))
            return;

        analysisState.applyResult (result);
        sendChangeMessage();
    });
}

void KameehAudioProcessor::resetAnalysis()
{
    fileAnalyzer.cancelAnalysis();
    const auto preservedMode = analysisState.mode;
    analysisState.clearToIdle();
    analysisState.mode = preservedMode;
    sendChangeMessage();
}

juce::AudioProcessorEditor* KameehAudioProcessor::createEditor()
{
    return new KameehAudioProcessorEditor (*this);
}

void KameehAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("KameehState");
    state.setProperty ("mode",        static_cast<int> (analysisState.mode), nullptr);
    state.setProperty ("hasResult",   analysisState.hasResult, nullptr);
    state.setProperty ("baseBpm",     analysisState.baseBpm, nullptr);
    state.setProperty ("displayBpm",  analysisState.displayBpm, nullptr);
    state.setProperty ("bpmLocked",   analysisState.bpmLocked, nullptr);
    state.setProperty ("keyName",     analysisState.keyName, nullptr);
    state.setProperty ("camelotCode", analysisState.camelotCode, nullptr);
    state.setProperty ("relativeKey", analysisState.relativeKey, nullptr);
    state.setProperty ("fileName",    analysisState.fileName, nullptr);
    state.setProperty ("fileSpecs",   analysisState.fileSpecs, nullptr);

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
            analysisState.hasResult   = static_cast<bool> (state.getProperty ("hasResult", false));
            analysisState.baseBpm     = static_cast<double> (state.getProperty ("baseBpm", 0.0));
            analysisState.displayBpm  = static_cast<double> (state.getProperty ("displayBpm", 0.0));
            analysisState.bpmLocked   = static_cast<bool> (state.getProperty ("bpmLocked", false));
            analysisState.keyName     = state.getProperty ("keyName", "---").toString();
            analysisState.camelotCode = state.getProperty ("camelotCode", "--").toString();
            analysisState.relativeKey = state.getProperty ("relativeKey", "---").toString();
            analysisState.fileName    = state.getProperty ("fileName", "").toString();
            analysisState.fileSpecs   = state.getProperty ("fileSpecs", "").toString();
            analysisState.status      = analysisState.hasResult
                                            ? kameeh::dsp::AnalysisStatus::Ready
                                            : kameeh::dsp::AnalysisStatus::Idle;
            sendChangeMessage();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KameehAudioProcessor();
}
