#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include "../DSP/AnalysisData.h"
#include "KameehTheme.h"
#include "KameehLookAndFeel.h"

namespace kameeh::ui
{

class WaveformSection final : public juce::Component
{
public:
    std::function<void()> onResetClicked;

    WaveformSection()
    {
        columnHalfRows.fill (0);

        KameehLookAndFeel::setButtonVariant (resetButton, KameehLookAndFeel::ButtonVariant::LightAction);
        resetButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        resetButton.onClick = [this]()
        {
            if (onResetClicked)
                onResetClicked();
        };

        addAndMakeVisible (resetButton);
    }

    void setState (const dsp::AnalysisState& state)
    {
        hasWaveform = (state.status == dsp::AnalysisStatus::Ready) && state.hasResult;
        ledActive   = (state.status == dsp::AnalysisStatus::Analyzing)
                      || (state.status == dsp::AnalysisStatus::Ready && state.hasResult);

        if (hasWaveform)
        {
            for (size_t i = 0; i < dsp::kWaveformColumns; ++i)
            {
                const float clamped = juce::jlimit (0.0f, 1.0f, state.waveformPeaks[i]);
                const float shaped  = std::pow (clamped, 0.85f);
                columnHalfRows[i]   = juce::jlimit (0, 7, static_cast<int> (std::round (shaped * 7.0f)));
            }
        }
        else
        {
            columnHalfRows.fill (0);
        }

        repaint();
    }

    void resized() override
    {
        resetButton.setBounds (getWidth() - 60, 28, 60, 31);
    }

    void paint (juce::Graphics& g) override
    {
        // Recessed horizontal dot-matrix screen
        const juce::Rectangle<float> screenBounds (0.0f, 0.0f, static_cast<float> (getWidth() - 72), 60.0f);

        g.setColour (juce::Colour (0xFFE7E7E2));
        g.fillRoundedRectangle (screenBounds, 8.0f);

        // Subtle top inner shadow for recessed hardware display depth
        juce::ColourGradient topShadow (juce::Colours::black.withAlpha (0.06f),
                                        screenBounds.getX(), screenBounds.getY(),
                                        juce::Colours::transparentBlack,
                                        screenBounds.getX(), screenBounds.getY() + 8.0f, false);
        g.setGradientFill (topShadow);
        g.fillRoundedRectangle (screenBounds.reduced (1.0f), 7.5f);

        g.setColour (juce::Colour (0xFFC8C8C0));
        g.drawRoundedRectangle (screenBounds.reduced (0.5f), 8.0f, 1.0f);

        drawDotMatrixWaveform (g, screenBounds);

        // Right side: orange LED above RESET button
        const float resetCenterX = static_cast<float> (getWidth() - 30);
        KameehLookAndFeel::drawLed (g, { resetCenterX, 12.0f }, 4.6f, Theme::accentOrange, ledActive);
    }

private:
    std::array<int, dsp::kWaveformColumns> columnHalfRows {};
    bool hasWaveform { false };
    bool ledActive   { false };

    juce::TextButton resetButton { "RESET" };

    void drawDotMatrixWaveform (juce::Graphics& g, juce::Rectangle<float> screenBounds) const
    {
        constexpr int numCols = static_cast<int> (dsp::kWaveformColumns);
        const int pitch   = 3;
        const int dotSize = 2;
        const int totalW  = numCols * pitch;
        const int startX  = static_cast<int> (screenBounds.getCentreX()) - totalW / 2;
        const int centerY = static_cast<int> (screenBounds.getCentreY()) - 1;

        const juce::Colour idleSpineCol { 0xFFB4B4AC };
        const juce::Colour coreDotCol   { 0xFF4C4C47 };
        const juce::Colour midDotCol    { 0xFF64645E };
        const juce::Colour tipDotCol    { 0xFF86867E };

        for (int col = 0; col < numCols; ++col)
        {
            const int x = startX + col * pitch;
            const int halfRows = columnHalfRows[static_cast<size_t> (col)];

            // Center horizontal spine dot (faint when empty/reset, dark when loaded)
            g.setColour (hasWaveform ? coreDotCol : idleSpineCol);
            g.fillRect (x, centerY, dotSize, dotSize);

            if (! hasWaveform)
                continue;

            for (int r = 1; r <= halfRows; ++r)
            {
                if (r == halfRows && halfRows >= 3)
                    g.setColour (tipDotCol);
                else if (r >= 4)
                    g.setColour (midDotCol);
                else
                    g.setColour (coreDotCol);

                g.fillRect (x, centerY - r * pitch, dotSize, dotSize);
                g.fillRect (x, centerY + r * pitch, dotSize, dotSize);
            }
        }
    }
};

} // namespace kameeh::ui
