#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "KameehTheme.h"

namespace kameeh::ui
{

class KameehLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    enum class ButtonVariant
    {
        LightAction,
        CopyClipboard,
        TactileOrange,
        TactileYellow
    };

    KameehLookAndFeel();
    ~KameehLookAndFeel() override = default;

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics& g,
                         juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    static void setButtonVariant (juce::Button& button, ButtonVariant variant);
    static ButtonVariant getButtonVariant (const juce::Button& button);

    // Reusable vector hardware primitives
    static void drawCornerScrew (juce::Graphics& g, juce::Point<float> center, float radius = 5.2f);
    static void drawPanelCard (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour fillColour);
    static void drawLed (juce::Graphics& g, juce::Point<float> center, float radius, juce::Colour colour, bool active = true);
    static void drawBadge (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& text, juce::Colour bgColour, float fontSize = 10.5f);
    static void drawClipboardIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour strokeColour);
    static void drawInstagramIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour strokeColour);
};

} // namespace kameeh::ui
