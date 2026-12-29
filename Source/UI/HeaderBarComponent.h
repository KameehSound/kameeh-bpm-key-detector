#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/AnalysisData.h"
#include "KameehTheme.h"
#include "KameehLookAndFeel.h"

namespace kameeh::ui
{

class HeaderBarComponent final : public juce::Component
{
public:
    std::function<void (dsp::OperatingMode)> onModeChanged;

    HeaderBarComponent()
    {
        setInterceptsMouseClicks (true, true);
    }

    void setMode (dsp::OperatingMode newMode)
    {
        if (currentMode != newMode)
        {
            currentMode = newMode;
            repaint();
        }
    }

    dsp::OperatingMode getMode() const noexcept { return currentMode; }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Left orange brand dot
        KameehLookAndFeel::drawLed (g, { 24.0f, 19.0f }, 5.0f, Theme::accentOrange, true);

        // Brand & plugin title
        g.setColour (Theme::textPrimary);
        g.setFont (Theme::makeFont (13.8f, true, 0.05f));
        g.drawText ("KAMEEH // BPM & KEY DETECTOR",
                    38, 0, 360, static_cast<int> (bounds.getHeight() - 2.0f),
                    juce::Justification::centredLeft, false);

        // Tactile DROP / LIVE hardware switch
        drawModeSwitch (g, getSwitchBounds());

        // Version tag
        g.setColour (Theme::textSecondary);
        g.setFont (Theme::makeFont (11.5f, false, 0.03f));
        g.drawText ("v1.0.0",
                    692, 0, 46, static_cast<int> (bounds.getHeight() - 2.0f),
                    juce::Justification::centredRight, false);

        // Bottom crisp chassis divider + 1px highlight
        const float lineY = bounds.getBottom() - 2.0f;
        g.setColour (Theme::dividerLine);
        g.drawHorizontalLine (static_cast<int> (lineY), 1.0f, bounds.getRight() - 1.0f);
        g.setColour (Theme::dividerHighlight);
        g.drawHorizontalLine (static_cast<int> (lineY + 1.0f), 1.0f, bounds.getRight() - 1.0f);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const bool overSwitch = getSwitchBounds().contains (e.position);
        setMouseCursor (overSwitch ? juce::MouseCursor::PointingHandCursor
                                   : juce::MouseCursor::NormalCursor);
        if (switchHovered != overSwitch)
        {
            switchHovered = overSwitch;
            repaint();
        }
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        if (switchHovered)
        {
            switchHovered = false;
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const auto sw = getSwitchBounds();
        if (! sw.contains (e.position))
            return;

        const auto nextMode = (e.position.x < sw.getCentreX())
                                  ? dsp::OperatingMode::Drop
                                  : ((currentMode == dsp::OperatingMode::Drop)
                                         ? dsp::OperatingMode::Live
                                         : dsp::OperatingMode::Drop);

        if (e.position.x >= sw.getCentreX())
            setMode (dsp::OperatingMode::Live);
        else
            setMode (nextMode);

        if (onModeChanged)
            onModeChanged (currentMode);
    }

private:
    dsp::OperatingMode currentMode { dsp::OperatingMode::Drop };
    bool switchHovered { false };

    juce::Rectangle<float> getSwitchBounds() const noexcept
    {
        return { 572.0f, 8.0f, 112.0f, 22.0f };
    }

    void drawModeSwitch (juce::Graphics& g, juce::Rectangle<float> sw) const
    {
        // Recessed track
        g.setColour (juce::Colour (0xFFE1E1DB));
        g.fillRoundedRectangle (sw, 5.0f);
        g.setColour (juce::Colour (0xFFC6C6BE));
        g.drawRoundedRectangle (sw, 5.0f, 1.0f);

        const float halfW = sw.getWidth() * 0.5f;
        const bool isLive = (currentMode == dsp::OperatingMode::Live);

        auto activeThumb = juce::Rectangle<float> (isLive ? sw.getX() + halfW : sw.getX(),
                                                   sw.getY(),
                                                   halfW,
                                                   sw.getHeight()).reduced (1.8f);

        // Raised active cap
        g.setColour (juce::Colours::black.withAlpha (0.08f));
        g.fillRoundedRectangle (activeThumb.translated (0.0f, 1.0f), 4.0f);

        g.setColour (switchHovered ? juce::Colours::white : Theme::keycapLight);
        g.fillRoundedRectangle (activeThumb, 4.0f);
        g.setColour (juce::Colour (0xFFB8B8B0));
        g.drawRoundedRectangle (activeThumb, 4.0f, 0.9f);

        auto dropRect = juce::Rectangle<float> (sw.getX(), sw.getY(), halfW, sw.getHeight());
        auto liveRect = juce::Rectangle<float> (sw.getX() + halfW, sw.getY(), halfW, sw.getHeight());

        // Small active LED dot inside selected mode
        const auto activeDotCenter = isLive
                                         ? juce::Point<float> (liveRect.getX() + 10.0f, liveRect.getCentreY())
                                         : juce::Point<float> (dropRect.getX() + 10.0f, dropRect.getCentreY());
        g.setColour (isLive ? Theme::accentGreen : Theme::accentOrange);
        g.fillEllipse (activeDotCenter.x - 2.2f, activeDotCenter.y - 2.2f, 4.4f, 4.4f);

        g.setFont (Theme::makeFont (9.8f, true, 0.04f));

        g.setColour (! isLive ? Theme::textPrimary : Theme::textMuted);
        g.drawText ("DROP",
                    dropRect.withTrimmedLeft (! isLive ? 8.0f : 0.0f).toNearestInt(),
                    juce::Justification::centred, false);

        g.setColour (isLive ? Theme::textPrimary : Theme::textMuted);
        g.drawText ("LIVE",
                    liveRect.withTrimmedLeft (isLive ? 8.0f : 0.0f).toNearestInt(),
                    juce::Justification::centred, false);
    }
};

} // namespace kameeh::ui
