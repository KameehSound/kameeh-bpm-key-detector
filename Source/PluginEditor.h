#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/KameehLookAndFeel.h"
#include "UI/HeaderBarComponent.h"
#include "UI/DropInputPanel.h"
#include "UI/TempoPanel.h"
#include "UI/TonalityPanel.h"
#include "UI/WaveformSection.h"

class KameehAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit KameehAudioProcessorEditor (KameehAudioProcessor&);
    ~KameehAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    KameehAudioProcessor& audioProcessor;

    kameeh::ui::KameehLookAndFeel lookAndFeel;

    kameeh::ui::HeaderBarComponent headerBar;
    kameeh::ui::DropInputPanel     dropInputPanel;
    kameeh::ui::TempoPanel         tempoPanel;
    kameeh::ui::TonalityPanel      tonalityPanel;
    kameeh::ui::WaveformSection    waveformSection;

    juce::Rectangle<float> instagramHotspot;
    bool instagramHovered { false };

    void syncPanelsFromState();
    void computeFooterHotspot();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KameehAudioProcessorEditor)
};
