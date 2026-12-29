#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include "PluginProcessor.h"
#include "UI/KameehLookAndFeel.h"
#include "UI/HeaderBarComponent.h"
#include "UI/DropInputPanel.h"
#include "UI/TempoPanel.h"
#include "UI/TonalityPanel.h"
#include "UI/WaveformSection.h"

class KameehAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         public juce::FileDragAndDropTarget,
                                         private juce::ChangeListener
{
public:
    explicit KameehAudioProcessorEditor (KameehAudioProcessor&);
    ~KameehAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

    // juce::FileDragAndDropTarget
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    KameehAudioProcessor& audioProcessor;

    kameeh::ui::KameehLookAndFeel lookAndFeel;

    kameeh::ui::HeaderBarComponent headerBar;
    kameeh::ui::DropInputPanel     dropInputPanel;
    kameeh::ui::TempoPanel         tempoPanel;
    kameeh::ui::TonalityPanel      tonalityPanel;
    kameeh::ui::WaveformSection    waveformSection;

    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Rectangle<float> instagramHotspot;
    bool instagramHovered { false };

    void changeListenerCallback (juce::ChangeBroadcaster* source) override;
    void openAudioFileChooser();
    void syncPanelsFromState();
    void computeFooterHotspot();
    juce::String getFooterStatusText() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KameehAudioProcessorEditor)
};
