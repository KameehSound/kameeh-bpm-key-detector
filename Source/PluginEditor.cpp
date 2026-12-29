#include "PluginEditor.h"
#include "UI/KameehTheme.h"

KameehAudioProcessorEditor::KameehAudioProcessorEditor (KameehAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (headerBar);
    addAndMakeVisible (dropInputPanel);
    addAndMakeVisible (tempoPanel);
    addAndMakeVisible (tonalityPanel);
    addAndMakeVisible (waveformSection);

    headerBar.onModeChanged = [this] (kameeh::dsp::OperatingMode newMode)
    {
        audioProcessor.getAnalysisState().mode = newMode;
        syncPanelsFromState();
    };

    tempoPanel.onBpmChanged = [this] (double updatedBpm)
    {
        audioProcessor.getAnalysisState().displayBpm = updatedBpm;
    };

    waveformSection.onResetClicked = [this]()
    {
        auto& state = audioProcessor.getAnalysisState();
        state.resetToDefaults();
        syncPanelsFromState();
    };

    setResizable (false, false);
    setSize (760, 420);

    syncPanelsFromState();
}

KameehAudioProcessorEditor::~KameehAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void KameehAudioProcessorEditor::syncPanelsFromState()
{
    const auto& state = audioProcessor.getAnalysisState();
    headerBar.setMode (state.mode);
    dropInputPanel.setState (state);
    tempoPanel.setState (state);
    tonalityPanel.setState (state);
    repaint();
}

void KameehAudioProcessorEditor::resized()
{
    headerBar.setBounds (0, 0, getWidth(), 39);

    constexpr int panelY = 80;
    constexpr int panelW = 226;
    constexpr int panelH = 222;

    dropInputPanel.setBounds (26,  panelY, panelW, panelH);
    tempoPanel.setBounds     (267, panelY, panelW, panelH);
    tonalityPanel.setBounds  (508, panelY, panelW, panelH);

    waveformSection.setBounds (26, 316, 708, 60);

    computeFooterHotspot();
}

void KameehAudioProcessorEditor::computeFooterHotspot()
{
    using kameeh::ui::Theme;
    const auto font = Theme::makeFont (10.5f, false, 0.03f);

    const juce::String handleText = "@kameeh_";
    const juce::String suffixText = juce::CharPointer_UTF8 (" \xe2\x80\xa2 FREEWARE \xe2\x80\xa2 V1.0");

    const float handleW = Theme::measureStringWidth (font, handleText);
    const float suffixW = Theme::measureStringWidth (font, suffixText);

    const float rightAnchor = 724.0f;
    const float suffixX     = rightAnchor - suffixW;
    const float handleX     = suffixX - handleW;
    const float iconX       = handleX - 17.0f;

    instagramHotspot = { iconX - 2.0f, 391.0f, (suffixX - iconX) + 4.0f, 18.0f };
}

void KameehAudioProcessorEditor::paint (juce::Graphics& g)
{
    using kameeh::ui::Theme;
    using kameeh::ui::KameehLookAndFeel;

    const auto bounds = getLocalBounds().toFloat();

    // Matte bone-grey chassis surface with subtle vertical shading
    juce::ColourGradient chassisGrad (Theme::chassisBg, 0.0f, 0.0f,
                                      Theme::chassisBgBottom, 0.0f, bounds.getBottom(), false);
    g.setGradientFill (chassisGrad);
    g.fillRect (bounds);

    // Subtle chassis outer border & top inner highlight
    g.setColour (juce::Colours::white.withAlpha (0.65f));
    g.drawRoundedRectangle (bounds.reduced (1.5f), 6.0f, 1.0f);

    g.setColour (Theme::chassisBorder);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    // 4 minimalist corner screws
    KameehLookAndFeel::drawCornerScrew (g, { 17.0f,  53.0f });
    KameehLookAndFeel::drawCornerScrew (g, { 743.0f, 53.0f });
    KameehLookAndFeel::drawCornerScrew (g, { 17.0f,  401.0f });
    KameehLookAndFeel::drawCornerScrew (g, { 743.0f, 401.0f });

    // Column titles above panels
    g.setColour (juce::Colour (0xFF4E4E4A));
    g.setFont (Theme::makeFont (12.5f, false, 0.04f));
    g.drawText ("01 // DROP INPUT", 28,  57, 220, 18, juce::Justification::centredLeft, false);
    g.drawText ("02 // TEMPO",      269, 57, 220, 18, juce::Justification::centredLeft, false);
    g.drawText ("03 // TONALITY",   510, 57, 220, 18, juce::Justification::centredLeft, false);

    // Footer left: dynamic status
    const bool isLive = (audioProcessor.getAnalysisState().mode == kameeh::dsp::OperatingMode::Live);
    const juce::String statusStr = isLive ? "STATUS: LIVE STREAM // LISTENING"
                                          : "STATUS: ANALYZED // READY";

    const auto footerFont = Theme::makeFont (10.5f, false, 0.03f);
    g.setFont (footerFont);
    g.setColour (Theme::textSecondary);
    g.drawText (statusStr, 36, 392, 300, 16, juce::Justification::centredLeft, false);

    // Footer right: Instagram icon + clickable @kameeh_ + "• FREEWARE • V1.0"
    const juce::String handleText = "@kameeh_";
    const juce::String suffixText = juce::CharPointer_UTF8 (" \xe2\x80\xa2 FREEWARE \xe2\x80\xa2 V1.0");

    const float handleW = Theme::measureStringWidth (footerFont, handleText);
    const float suffixW = Theme::measureStringWidth (footerFont, suffixText);

    const float rightAnchor = 724.0f;
    const float suffixX     = rightAnchor - suffixW;
    const float handleX     = suffixX - handleW;
    const float iconX       = handleX - 17.0f;

    const auto socialCol = instagramHovered ? Theme::accentOrange : Theme::textSecondary;
    KameehLookAndFeel::drawInstagramIcon (g, { iconX, 394.0f, 12.0f, 12.0f }, socialCol);

    g.setColour (instagramHovered ? Theme::accentOrange : juce::Colour (0xFF3E3E3A));
    g.drawText (handleText,
                static_cast<int> (std::floor (handleX)), 392,
                static_cast<int> (std::ceil (handleW)) + 4, 16,
                juce::Justification::centredLeft, false);

    if (instagramHovered)
    {
        g.drawHorizontalLine (406, handleX, handleX + handleW);
    }

    g.setColour (Theme::textSecondary);
    g.drawText (suffixText,
                static_cast<int> (std::floor (suffixX)), 392,
                static_cast<int> (std::ceil (suffixW)) + 4, 16,
                juce::Justification::centredLeft, false);
}

void KameehAudioProcessorEditor::mouseMove (const juce::MouseEvent& event)
{
    const bool overHandle = instagramHotspot.contains (event.position);
    setMouseCursor (overHandle ? juce::MouseCursor::PointingHandCursor
                               : juce::MouseCursor::NormalCursor);

    if (instagramHovered != overHandle)
    {
        instagramHovered = overHandle;
        repaint (instagramHotspot.toNearestInt().expanded (4));
    }
}

void KameehAudioProcessorEditor::mouseExit (const juce::MouseEvent&)
{
    setMouseCursor (juce::MouseCursor::NormalCursor);
    if (instagramHovered)
    {
        instagramHovered = false;
        repaint (instagramHotspot.toNearestInt().expanded (4));
    }
}

void KameehAudioProcessorEditor::mouseUp (const juce::MouseEvent& event)
{
    if (instagramHotspot.contains (event.position))
    {
        juce::URL ("https://instagram.com/kameeh_").launchInDefaultBrowser();
    }
}
