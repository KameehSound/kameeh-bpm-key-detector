#include "KameehLookAndFeel.h"

namespace kameeh::ui
{

namespace
{
    const juce::Identifier kVariantPropId { "kameehButtonVariant" };
}

KameehLookAndFeel::KameehLookAndFeel()
{
    setDefaultSansSerifTypefaceName (Theme::getMonoFontName());
}

void KameehLookAndFeel::setButtonVariant (juce::Button& button, ButtonVariant variant)
{
    button.getProperties().set (kVariantPropId, static_cast<int> (variant));
}

KameehLookAndFeel::ButtonVariant KameehLookAndFeel::getButtonVariant (const juce::Button& button)
{
    const int raw = button.getProperties().getWithDefault (kVariantPropId, 0);
    return static_cast<ButtonVariant> (raw);
}

void KameehLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& /*backgroundColour*/,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const auto variant = getButtonVariant (button);

    if (variant == ButtonVariant::TactileOrange || variant == ButtonVariant::TactileYellow)
    {
        const bool isOrange = (variant == ButtonVariant::TactileOrange);

        // Recessed hardware socket bezel
        auto socketRect = bounds.reduced (0.5f);
        g.setColour (Theme::socketBg);
        g.fillRoundedRectangle (socketRect, 9.0f);
        g.setColour (juce::Colour (0xFFC6C6BE));
        g.drawRoundedRectangle (socketRect, 9.0f, 1.0f);

        // Raised 3D keycap inside socket
        auto capArea = socketRect.reduced (3.5f);
        const float pressShift = shouldDrawButtonAsDown ? 1.6f : 0.0f;

        // Soft drop shadow
        if (! shouldDrawButtonAsDown)
        {
            g.setColour (juce::Colours::black.withAlpha (0.16f));
            g.fillRoundedRectangle (capArea.translated (0.0f, 2.2f), 7.0f);
        }

        // Bottom 3D skirt / bevel
        const auto bevelCol = isOrange ? Theme::accentOrangeDark : Theme::accentYellowDark;
        g.setColour (bevelCol);
        g.fillRoundedRectangle (capArea.withTrimmedTop (2.0f), 7.0f);

        // Top keycap face
        auto topFace = capArea.withTrimmedBottom (shouldDrawButtonAsDown ? 1.0f : 3.0f)
                              .translated (0.0f, pressShift * 0.6f);

        const auto topCol = isOrange
                                ? (shouldDrawButtonAsHighlighted ? juce::Colour (0xFFFF681F) : juce::Colour (0xFFF45814))
                                : (shouldDrawButtonAsHighlighted ? juce::Colour (0xFFFFCA33) : juce::Colour (0xFFF6BC18));
        const auto botCol = isOrange
                                ? juce::Colour (0xFFE54B08)
                                : juce::Colour (0xFFE8AB06);

        juce::ColourGradient grad (topCol, topFace.getX(), topFace.getY(),
                                   botCol, topFace.getX(), topFace.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (topFace, 6.5f);

        // Subtle specular top rim
        g.setColour (juce::Colours::white.withAlpha (isOrange ? 0.28f : 0.42f));
        g.drawRoundedRectangle (topFace.reduced (0.7f), 6.0f, 1.0f);
        return;
    }

    // LightAction & CopyClipboard tactile buttons
    auto btnRect = bounds.reduced (1.0f);
    const float yOffset = shouldDrawButtonAsDown ? 1.0f : 0.0f;

    if (! shouldDrawButtonAsDown)
    {
        g.setColour (juce::Colours::black.withAlpha (0.08f));
        g.fillRoundedRectangle (btnRect.translated (0.0f, 1.8f), 6.0f);
    }

    auto faceRect = btnRect.withTrimmedBottom (1.2f).translated (0.0f, yOffset);
    const bool isCopied = (variant == ButtonVariant::CopyClipboard && button.getButtonText() == "COPIED!");

    const auto fillCol = shouldDrawButtonAsDown
                             ? juce::Colour (0xFFEBEBE5)
                             : (shouldDrawButtonAsHighlighted ? Theme::keycapLightHover : Theme::keycapLight);
    g.setColour (fillCol);
    g.fillRoundedRectangle (faceRect, 6.0f);

    // Subtle bottom inner edge
    g.setColour (juce::Colour (0xFFE0E0D8));
    g.drawHorizontalLine (static_cast<int> (faceRect.getBottom() - 1.0f),
                          faceRect.getX() + 4.0f, faceRect.getRight() - 4.0f);

    g.setColour (isCopied ? Theme::accentGreen : juce::Colour (0xFFBEBEB6));
    g.drawRoundedRectangle (faceRect, 6.0f, 1.1f);
}

void KameehLookAndFeel::drawButtonText (juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool /*shouldDrawButtonAsHighlighted*/,
                                        bool shouldDrawButtonAsDown)
{
    const auto variant = getButtonVariant (button);
    auto bounds = button.getLocalBounds().toFloat();
    if (shouldDrawButtonAsDown)
        bounds = bounds.translated (0.0f, 1.0f);

    if (variant == ButtonVariant::TactileOrange || variant == ButtonVariant::TactileYellow)
    {
        const bool isOrange = (variant == ButtonVariant::TactileOrange);
        auto textArea = bounds.reduced (4.0f).withTrimmedBottom (shouldDrawButtonAsDown ? 0.5f : 2.5f);
        g.setColour (isOrange ? juce::Colours::white : Theme::textPrimary);
        g.setFont (Theme::makeFont (19.0f, true));
        g.drawText (button.getButtonText(), textArea.toNearestInt(), juce::Justification::centred, false);
        return;
    }

    if (variant == ButtonVariant::CopyClipboard)
    {
        const auto text = button.getButtonText();
        const bool isCopied = (text == "COPIED!");
        auto contentArea = bounds.withTrimmedBottom (1.0f);

        if (isCopied)
        {
            g.setColour (juce::Colour (0xFF1E9E54));
            g.setFont (Theme::makeFont (10.0f, true, 0.02f));
            g.drawText (text, contentArea.toNearestInt(), juce::Justification::centred, false);
        }
        else
        {
            const float iconW = 10.0f;
            const float iconH = 12.0f;
            const float startX = contentArea.getX() + 10.5f;
            const float iconY = contentArea.getCentreY() - iconH * 0.5f;

            drawClipboardIcon (g, { startX, iconY, iconW, iconH }, Theme::textPrimary);

            auto textRect = contentArea.withLeft (startX + iconW + 5.0f).withRight (contentArea.getRight() - 6.0f);
            g.setColour (Theme::textPrimary);
            g.setFont (Theme::makeFont (10.8f, true, 0.03f));
            g.drawText (text, textRect.toNearestInt(), juce::Justification::centredLeft, false);
        }
        return;
    }

    // LightAction (e.g. RESET)
    g.setColour (Theme::textPrimary);
    g.setFont (Theme::makeFont (11.0f, true, 0.04f));
    g.drawText (button.getButtonText(),
                bounds.withTrimmedBottom (1.0f).toNearestInt(),
                juce::Justification::centred,
                false);
}

void KameehLookAndFeel::drawCornerScrew (juce::Graphics& g, juce::Point<float> center, float radius)
{
    // Outer recessed countersink shadow
    g.setColour (juce::Colour (0xFFD4D4CC));
    g.fillEllipse (center.x - radius - 1.0f, center.y - radius - 1.0f,
                   (radius + 1.0f) * 2.0f, (radius + 1.0f) * 2.0f);

    // Metallic screw head gradient
    juce::ColourGradient metalGrad (juce::Colour (0xFFC2C2BA), center.x - radius * 0.5f, center.y - radius * 0.6f,
                                    juce::Colour (0xFF969690), center.x + radius * 0.6f, center.y + radius * 0.7f, false);
    g.setGradientFill (metalGrad);
    g.fillEllipse (center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xFF82827C));
    g.drawEllipse (center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f, 0.8f);

    // Minimalist Phillips cross slot
    const float slotHalf = radius * 0.52f;
    g.setColour (juce::Colour (0xFF5C5C56));
    g.drawLine (center.x - slotHalf, center.y, center.x + slotHalf, center.y, 1.25f);
    g.drawLine (center.x, center.y - slotHalf, center.x, center.y + slotHalf, 1.25f);
}

void KameehLookAndFeel::drawPanelCard (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour fillColour)
{
    // Subtle outer elevation shadow
    g.setColour (juce::Colours::black.withAlpha (0.03f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.0f), 8.0f);

    g.setColour (fillColour);
    g.fillRoundedRectangle (bounds, 8.0f);

    g.setColour (Theme::panelBorder);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
}

void KameehLookAndFeel::drawLed (juce::Graphics& g, juce::Point<float> center, float radius, juce::Colour colour, bool active)
{
    if (active)
    {
        g.setColour (colour.withAlpha (0.18f));
        g.fillEllipse (center.x - radius * 1.45f, center.y - radius * 1.45f,
                       radius * 2.9f, radius * 2.9f);
    }

    g.setColour (active ? colour : juce::Colour (0xFFC4C4BC));
    g.fillEllipse (center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);
}

void KameehLookAndFeel::drawBadge (juce::Graphics& g,
                                   juce::Rectangle<float> bounds,
                                   const juce::String& text,
                                   juce::Colour bgColour,
                                   float fontSize)
{
    g.setColour (bgColour);
    g.fillRoundedRectangle (bounds, 4.0f);

    g.setColour (juce::Colours::white);
    g.setFont (Theme::makeFont (fontSize, true, 0.04f));
    g.drawText (text, bounds.toNearestInt(), juce::Justification::centred, false);
}

void KameehLookAndFeel::drawClipboardIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour strokeColour)
{
    g.setColour (strokeColour);

    // Board body
    auto board = area.withTrimmedTop (1.8f);
    g.drawRoundedRectangle (board, 1.4f, 1.2f);

    // Top clip tab
    const float clipW = area.getWidth() * 0.52f;
    juce::Rectangle<float> clipRect (area.getCentreX() - clipW * 0.5f, area.getY(), clipW, 2.8f);
    g.fillRoundedRectangle (clipRect, 0.8f);
}

void KameehLookAndFeel::drawInstagramIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour strokeColour)
{
    g.setColour (strokeColour);
    g.drawRoundedRectangle (area, 3.2f, 1.2f);

    const float lensR = area.getWidth() * 0.23f;
    g.drawEllipse (area.getCentreX() - lensR, area.getCentreY() - lensR,
                   lensR * 2.0f, lensR * 2.0f, 1.15f);

    g.fillEllipse (area.getRight() - 3.4f, area.getY() + 2.1f, 1.4f, 1.4f);
}

} // namespace kameeh::ui
