#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/AnalysisData.h"
#include "KameehTheme.h"
#include "KameehLookAndFeel.h"

namespace kameeh::ui
{

class TempoPanel final : public juce::Component,
                         private juce::Timer
{
public:
    std::function<void (double)> onBpmChanged;

    TempoPanel()
    {
        KameehLookAndFeel::setButtonVariant (div2Button, KameehLookAndFeel::ButtonVariant::TactileOrange);
        KameehLookAndFeel::setButtonVariant (mul2Button, KameehLookAndFeel::ButtonVariant::TactileYellow);
        KameehLookAndFeel::setButtonVariant (copyButton, KameehLookAndFeel::ButtonVariant::CopyClipboard);

        div2Button.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        mul2Button.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        copyButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);

        div2Button.onClick = [this]()
        {
            if (! hasValidBpm() || bpm * 0.5 < 20.0)
                return;

            bpm = std::round ((bpm * 0.5) * 10.0) / 10.0;
            if (onBpmChanged)
                onBpmChanged (bpm);
            repaint();
        };

        mul2Button.onClick = [this]()
        {
            if (! hasValidBpm() || bpm * 2.0 > 999.0)
                return;

            bpm = std::round ((bpm * 2.0) * 10.0) / 10.0;
            if (onBpmChanged)
                onBpmChanged (bpm);
            repaint();
        };

        copyButton.onClick = [this]()
        {
            if (! hasValidBpm())
                return;

            juce::SystemClipboard::copyTextToClipboard (juce::String (bpm, 1));
            copyButton.setButtonText ("COPIED!");
            copyButton.repaint();
            startTimer (1000);
        };

        addAndMakeVisible (div2Button);
        addAndMakeVisible (mul2Button);
        addAndMakeVisible (copyButton);
    }

    ~TempoPanel() override
    {
        stopTimer();
    }

    void setState (const dsp::AnalysisState& state)
    {
        bpm    = (state.status == dsp::AnalysisStatus::Ready) ? state.displayBpm : 0.0;
        locked = (state.status == dsp::AnalysisStatus::Ready) && state.bpmLocked && (bpm > 0.0);

        const bool controlsActive = hasValidBpm();
        div2Button.setEnabled (controlsActive);
        mul2Button.setEnabled (controlsActive);
        copyButton.setEnabled (controlsActive);

        if (! controlsActive && copyButton.getButtonText() != "COPY")
        {
            stopTimer();
            copyButton.setButtonText ("COPY");
        }

        repaint();
    }

    void resized() override
    {
        div2Button.setBounds (14, 137, 60, 63);
        mul2Button.setBounds (81, 137, 60, 63);
        copyButton.setBounds (148, 140, 64, 29);
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        KameehLookAndFeel::drawPanelCard (g, bounds, Theme::panelElevatedBg);

        // Card header row
        g.setColour (Theme::textPrimary);
        g.setFont (Theme::makeFont (13.8f, true, 0.03f));
        g.drawText ("BPM", 16, 11, 80, 18, juce::Justification::centredLeft, false);

        // Top-right rounded orange square accent
        g.setColour (Theme::accentOrange);
        g.fillRoundedRectangle ({ bounds.getWidth() - 32.0f, 12.0f, 16.0f, 16.0f }, 3.8f);

        // Header divider
        g.setColour (juce::Colour (0xFFE0E0D8));
        g.drawHorizontalLine (38, 14.0f, bounds.getWidth() - 14.0f);

        // Large BPM value ("---" when Idle/Analyzing, "128.0" when Ready)
        const bool valid = hasValidBpm();
        const juce::String bpmText = valid ? juce::String (bpm, 1) : "---";
        const float fontSize = (bpmText.length() > 5) ? 42.0f : 50.0f;
        const auto bpmFont = Theme::makeFont (fontSize, true, -0.015f);

        g.setColour (valid ? Theme::textPrimary : Theme::textMuted);
        g.setFont (bpmFont);
        g.drawText (bpmText, 15, 55, 152, 54, juce::Justification::centredLeft, false);

        // Orange BPM badge aligned snugly next to the BPM digits
        const float textW = Theme::measureStringWidth (bpmFont, bpmText);
        const float badgeX = valid
                                 ? juce::jlimit (118.0f, 165.0f, 15.0f + textW + 8.0f)
                                 : 161.0f;
        KameehLookAndFeel::drawBadge (g, { badgeX, 76.0f, 46.0f, 23.0f }, "BPM", Theme::accentOrange, 12.2f);

        // Green LOCKED LED indicator below COPY button (OFF while Idle / Analyzing!)
        KameehLookAndFeel::drawLed (g, { 157.0f, 189.0f }, 3.5f, Theme::accentGreen, locked);

        g.setColour (locked ? Theme::textSecondary : Theme::textMuted);
        g.setFont (Theme::makeFont (10.0f, false, 0.04f));
        g.drawText ("LOCKED", 167, 181, 48, 16, juce::Justification::centredLeft, false);
    }

private:
    double bpm  { 0.0 };
    bool locked { false };

    juce::TextButton div2Button { juce::CharPointer_UTF8 ("\xc3\xb7" "2") };
    juce::TextButton mul2Button { juce::CharPointer_UTF8 ("\xc3\x97" "2") };
    juce::TextButton copyButton { "COPY" };

    bool hasValidBpm() const noexcept { return bpm > 0.0; }

    void timerCallback() override
    {
        stopTimer();
        copyButton.setButtonText ("COPY");
        copyButton.repaint();
    }
};

} // namespace kameeh::ui
