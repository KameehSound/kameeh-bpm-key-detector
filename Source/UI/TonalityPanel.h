#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/AnalysisData.h"
#include "KameehTheme.h"
#include "KameehLookAndFeel.h"

namespace kameeh::ui
{

class TonalityPanel final : public juce::Component,
                            private juce::Timer
{
public:
    TonalityPanel()
    {
        KameehLookAndFeel::setButtonVariant (copyButton, KameehLookAndFeel::ButtonVariant::CopyClipboard);
        copyButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);

        copyButton.onClick = [this]()
        {
            juce::SystemClipboard::copyTextToClipboard (keyName + " (" + camelotCode + ")");
            copyButton.setButtonText ("COPIED!");
            copyButton.repaint();
            startTimer (1000);
        };

        addAndMakeVisible (copyButton);
    }

    ~TonalityPanel() override
    {
        stopTimer();
    }

    void setState (const dsp::AnalysisState& state)
    {
        keyName     = state.keyName;
        camelotCode = state.camelotCode;
        relativeKey = state.relativeKey;
        repaint();
    }

    void resized() override
    {
        copyButton.setBounds (146, 140, 66, 29);
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        KameehLookAndFeel::drawPanelCard (g, bounds, Theme::panelElevatedBg);

        // Card header row
        g.setColour (Theme::textPrimary);
        g.setFont (Theme::makeFont (13.8f, true, 0.03f));
        g.drawText ("KEY", 16, 11, 80, 18, juce::Justification::centredLeft, false);

        // Cyan KEY badge
        KameehLookAndFeel::drawBadge (g, { bounds.getWidth() - 54.0f, 10.5f, 38.0f, 19.0f }, "KEY", Theme::accentCyan, 10.5f);

        // Header divider
        g.setColour (juce::Colour (0xFFE0E0D8));
        g.drawHorizontalLine (38, 14.0f, bounds.getWidth() - 14.0f);

        // Large Key text ("A MIN")
        g.setColour (Theme::textPrimary);
        g.setFont (Theme::makeFont (45.0f, true, 0.005f));
        g.drawText (keyName, 15, 54, 152, 50, juce::Justification::centredLeft, false);

        // Circular Camelot badge ("8A")
        const juce::Point<float> badgeCenter (189.0f, 80.0f);
        const float badgeRadius = 20.0f;
        g.setColour (juce::Colour (0xFFF8F8F4));
        g.fillEllipse (badgeCenter.x - badgeRadius, badgeCenter.y - badgeRadius,
                       badgeRadius * 2.0f, badgeRadius * 2.0f);
        g.setColour (juce::Colour (0xFFC8C8C0));
        g.drawEllipse (badgeCenter.x - badgeRadius, badgeCenter.y - badgeRadius,
                       badgeRadius * 2.0f, badgeRadius * 2.0f, 1.3f);

        g.setColour (Theme::accentOrange);
        g.setFont (Theme::makeFont (15.5f, true));
        g.drawText (camelotCode,
                    static_cast<int> (badgeCenter.x - badgeRadius),
                    static_cast<int> (badgeCenter.y - badgeRadius),
                    static_cast<int> (badgeRadius * 2.0f),
                    static_cast<int> (badgeRadius * 2.0f),
                    juce::Justification::centred, false);

        // Relative key line ("RELATIVE: C MAJ")
        const auto relLabelFont = Theme::makeFont (10.5f, false, 0.02f);
        const juce::String relPrefix = "RELATIVE: ";
        g.setFont (relLabelFont);
        g.setColour (Theme::textSecondary);
        g.drawText (relPrefix, 16, 107, 80, 15, juce::Justification::centredLeft, false);

        const int relValX = 16 + static_cast<int> (std::ceil (Theme::measureStringWidth (relLabelFont, relPrefix))) + 3;
        g.setFont (Theme::makeFont (10.5f, true, 0.02f));
        g.setColour (Theme::textPrimary);
        g.drawText (relativeKey, relValX, 107, 90, 15, juce::Justification::centredLeft, false);

        // Minimalist circular Camelot wheel
        drawCamelotWheel (g, { 52.0f, 170.0f }, 31.0f);
    }

private:
    juce::String keyName     { "A MIN" };
    juce::String camelotCode { "8A" };
    juce::String relativeKey { "C MAJ" };

    juce::TextButton copyButton { "COPY" };

    void timerCallback() override
    {
        stopTimer();
        copyButton.setButtonText ("COPY");
        copyButton.repaint();
    }

    void drawCamelotWheel (juce::Graphics& g, juce::Point<float> center, float outerRadius) const
    {
        // Parse Camelot number 1..12 so 8A sits directly at 6 o'clock (matching reference layout)
        const int camelotNum = juce::jlimit (1, 12, camelotCode.getIntValue());
        const int activeSlot = (camelotNum + 10) % 12; // 8 -> slot 6 (180 deg / bottom)

        const float stepRad = juce::MathConstants<float>::twoPi / 12.0f;
        const float gapRad  = 0.045f;
        const float innerRatio = 0.58f;

        const juce::Rectangle<float> wheelBounds (center.x - outerRadius,
                                                  center.y - outerRadius,
                                                  outerRadius * 2.0f,
                                                  outerRadius * 2.0f);

        for (int slot = 0; slot < 12; ++slot)
        {
            const float midAngle = static_cast<float> (slot) * stepRad;
            const float startA   = midAngle - stepRad * 0.5f + gapRad * 0.5f;
            const float endA     = midAngle + stepRad * 0.5f - gapRad * 0.5f;

            juce::Path seg;
            seg.addPieSegment (wheelBounds, startA, endA, innerRatio);

            g.setColour (slot == activeSlot ? Theme::accentOrange : juce::Colour (0xFFD4D4CC));
            g.fillPath (seg);
        }

        // Inner center disc
        const float innerR = outerRadius * innerRatio - 0.8f;
        g.setColour (juce::Colour (0xFFEFEFEA));
        g.fillEllipse (center.x - innerR, center.y - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour (Theme::accentOrange);
        g.setFont (Theme::makeFont (13.2f, true));
        g.drawText (camelotCode,
                    static_cast<int> (center.x - innerR),
                    static_cast<int> (center.y - innerR),
                    static_cast<int> (innerR * 2.0f),
                    static_cast<int> (innerR * 2.0f),
                    juce::Justification::centred, false);
    }
};

} // namespace kameeh::ui
