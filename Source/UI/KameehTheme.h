#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace kameeh::ui
{

struct Theme
{
    // Primary chassis & panel surfaces
    static inline const juce::Colour chassisBg        { 0xFFF2F2EE };
    static inline const juce::Colour chassisBgBottom  { 0xFFEFEFEA };
    static inline const juce::Colour chassisBorder    { 0xFFD0D0C8 };
    static inline const juce::Colour dividerLine      { 0xFFDCDCD4 };
    static inline const juce::Colour dividerHighlight { 0xFFF9F9F6 };

    // Internal panels
    static inline const juce::Colour panelBg          { 0xFFEBEBE6 };
    static inline const juce::Colour panelElevatedBg  { 0xFFF3F3EF };
    static inline const juce::Colour panelDropBg      { 0xFFE6E6E1 };
    static inline const juce::Colour panelBorder      { 0xFFD0D0C8 };
    static inline const juce::Colour innerCardBg      { 0xFFF5F5F1 };

    // Typography
    static inline const juce::Colour textPrimary      { 0xFF1A1A1A };
    static inline const juce::Colour textSecondary    { 0xFF666662 };
    static inline const juce::Colour textMuted        { 0xFF7A7A74 };

    // Accents
    static inline const juce::Colour accentOrange     { 0xFFFF5500 };
    static inline const juce::Colour accentOrangeDark { 0xFFC63F00 };
    static inline const juce::Colour accentYellow     { 0xFFFFB800 };
    static inline const juce::Colour accentYellowDark { 0xFFC88D00 };
    static inline const juce::Colour accentCyan       { 0xFF00AEEF };
    static inline const juce::Colour accentGreen      { 0xFF2ECC71 };

    // Button surfaces
    static inline const juce::Colour keycapLight      { 0xFFF7F7F3 };
    static inline const juce::Colour keycapLightHover { 0xFFFFFFFF };
    static inline const juce::Colour keycapBorder     { 0xFFC4C4BC };
    static inline const juce::Colour socketBg         { 0xFFDDDDD5 };

    static juce::String getMonoFontName()
    {
        static const juce::String chosen = []() -> juce::String
        {
            const auto available = juce::Font::findAllTypefaceNames();
            const char* preferred[] = {
                "JetBrains Mono",
                "SF Mono",
                "Menlo",
                "Consolas",
                "DejaVu Sans Mono",
                "Liberation Mono",
                "Ubuntu Mono"
            };

            for (const auto* candidate : preferred)
            {
                if (available.contains (candidate, true))
                    return candidate;
            }

            return juce::Font::getDefaultMonospacedFontName();
        }();

        return chosen;
    }

    static juce::Font makeFont (float heightPx, bool bold = false, float extraKerning = 0.0f)
    {
        juce::FontOptions opts (getMonoFontName(), heightPx, bold ? juce::Font::bold : juce::Font::plain);
        juce::Font font (opts);
        if (! juce::approximatelyEqual (extraKerning, 0.0f))
            font = font.withExtraKerningFactor (extraKerning);
        return font;
    }

    static float measureStringWidth (const juce::Font& font, const juce::String& text)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (font, text, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getRight();
    }
};

} // namespace kameeh::ui
