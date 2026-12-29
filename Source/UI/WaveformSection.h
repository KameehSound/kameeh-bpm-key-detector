#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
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
        generatePlaceholderEnvelope();

        KameehLookAndFeel::setButtonVariant (resetButton, KameehLookAndFeel::ButtonVariant::LightAction);
        resetButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        resetButton.onClick = [this]()
        {
            if (onResetClicked)
                onResetClicked();
        };

        addAndMakeVisible (resetButton);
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
        KameehLookAndFeel::drawLed (g, { resetCenterX, 12.0f }, 4.6f, Theme::accentOrange, true);
    }

private:
    static constexpr int kNumColumns = 196;
    std::array<int, kNumColumns> columnHalfRows {};

    juce::TextButton resetButton { "RESET" };

    void generatePlaceholderEnvelope()
    {
        // Deterministic 4-bar electronic loop transient envelope quantized to discrete dot-matrix rows (0..7)
        for (int i = 0; i < kNumColumns; ++i)
        {
            const float norm = static_cast<float> (i) / static_cast<float> (kNumColumns);
            const float barPos = std::fmod (norm * 4.0f, 1.0f);

            // Multi-hit rhythmic pattern within each bar (downbeat, offbeat, snare, syncopated synth hit)
            auto hitEnv = [] (float pos, float trigger, float decay, float gain) -> float
            {
                const float d = pos - trigger;
                if (d < 0.0f || d > 0.28f)
                    return 0.0f;
                const float attack = juce::jmin (1.0f, d / 0.012f);
                return gain * attack * std::exp (-d * decay);
            };

            float amp = 0.24f + 0.07f * std::sin (norm * 52.0f);
            amp = juce::jmax (amp, hitEnv (barPos, 0.01f, 11.5f, 1.00f));
            amp = juce::jmax (amp, hitEnv (barPos, 0.19f, 13.5f, 0.80f));
            amp = juce::jmax (amp, hitEnv (barPos, 0.35f, 10.5f, 0.94f));
            amp = juce::jmax (amp, hitEnv (barPos, 0.55f, 13.0f, 0.76f));
            amp = juce::jmax (amp, hitEnv (barPos, 0.73f, 11.5f, 0.88f));
            amp = juce::jmax (amp, hitEnv (barPos, 0.87f, 16.0f, 0.56f));

            // Deterministic high-frequency texture modulation
            const float ripple = 0.82f + 0.18f * std::sin (static_cast<float> (i) * 1.85f);
            amp *= ripple;

            // Quiet lead-in/out margins and midpoint phrase breath gap
            if (i < 12)
                amp *= 0.32f;
            if (i > kNumColumns - 10)
                amp *= static_cast<float> (kNumColumns - i) / 10.0f;
            if (norm > 0.465f && norm < 0.495f)
                amp *= 0.12f;

            columnHalfRows[static_cast<size_t> (i)] = juce::jlimit (0, 7, static_cast<int> (std::round (amp * 7.2f)));
        }
    }

    void drawDotMatrixWaveform (juce::Graphics& g, juce::Rectangle<float> screenBounds) const
    {
        const int pitch   = 3;
        const int dotSize = 2;
        const int totalW  = kNumColumns * pitch;
        const int startX  = static_cast<int> (screenBounds.getCentreX()) - totalW / 2;
        const int centerY = static_cast<int> (screenBounds.getCentreY()) - 1;

        const juce::Colour coreDotCol { 0xFF4C4C47 };
        const juce::Colour midDotCol  { 0xFF64645E };
        const juce::Colour tipDotCol  { 0xFF86867E };

        for (int col = 0; col < kNumColumns; ++col)
        {
            const int x = startX + col * pitch;
            const int halfRows = columnHalfRows[static_cast<size_t> (col)];

            // Center horizontal spine dot
            g.setColour (coreDotCol);
            g.fillRect (x, centerY, dotSize, dotSize);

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
