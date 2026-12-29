#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "../DSP/AnalysisData.h"
#include "KameehTheme.h"
#include "KameehLookAndFeel.h"

namespace kameeh::ui
{

class DropInputPanel final : public juce::Component
{
public:
    std::function<void()> onBrowseRequested;

    DropInputPanel()
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setState (const dsp::AnalysisState& state)
    {
        currentMode   = state.mode;
        currentStatus = state.status;
        fileName      = state.fileName;
        fileSpecs     = state.fileSpecs;

        setMouseCursor (currentMode == dsp::OperatingMode::Drop
                            ? juce::MouseCursor::PointingHandCursor
                            : juce::MouseCursor::NormalCursor);
        repaint();
    }

    void setDragOver (bool isDraggingFile)
    {
        if (fileDragOver != isDraggingFile)
        {
            fileDragOver = isDraggingFile;
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent& event) override
    {
        if (currentMode == dsp::OperatingMode::Drop
            && getLocalBounds().contains (event.getPosition())
            && onBrowseRequested)
        {
            onBrowseRequested();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const bool isLive = (currentMode == dsp::OperatingMode::Live);
        const bool showDropHighlight = (fileDragOver && ! isLive);

        KameehLookAndFeel::drawPanelCard (g, bounds, Theme::panelDropBg);

        if (showDropHighlight)
        {
            g.setColour (Theme::accentOrange.withAlpha (0.05f));
            g.fillRoundedRectangle (bounds.reduced (2.0f), 7.0f);
        }

        // Inner dashed rounded frame with top center break for "KAMEEH AUDIO LABS"
        auto dashedRect = bounds.reduced (10.5f);
        juce::Path borderPath;
        borderPath.addRoundedRectangle (dashedRect, 6.0f);

        juce::Path dashedPath;
        const float dashLengths[] = { 3.5f, 3.0f };
        juce::PathStrokeType (showDropHighlight ? 1.6f : 1.0f)
            .createDashedStroke (dashedPath, borderPath, dashLengths, 2);

        {
            juce::Graphics::ScopedSaveState save (g);
            juce::Rectangle<int> labelCutout (static_cast<int> (bounds.getCentreX() - 62.0f),
                                              static_cast<int> (dashedRect.getY() - 5.0f),
                                              124, 12);
            g.excludeClipRegion (labelCutout);
            g.setColour (showDropHighlight ? Theme::accentOrange : juce::Colour (0xFFB8B8B0));
            g.fillPath (dashedPath);
        }

        // Top micro-header
        g.setColour (showDropHighlight ? Theme::accentOrange : Theme::textMuted);
        g.setFont (Theme::makeFont (9.2f, false, 0.08f));
        g.drawText ("KAMEEH AUDIO LABS",
                    0, static_cast<int> (dashedRect.getY() - 6.0f), getWidth(), 12,
                    juce::Justification::centred, false);

        // Minimalist vector cassette + soundwaves
        drawCassetteIllustration (g, { bounds.getCentreX(), 66.0f }, isLive);

        // Primary & secondary callout text
        if (isLive)
        {
            g.setColour (Theme::accentOrange);
            g.setFont (Theme::makeFont (13.8f, true, 0.03f));
            g.drawText ("LISTENING TO DAW...",
                        12, 106, getWidth() - 24, 20,
                        juce::Justification::centred, false);

            g.setColour (Theme::textSecondary);
            g.setFont (Theme::makeFont (9.8f, false, 0.04f));
            g.drawText ("REAL-TIME HOST INPUT",
                        12, 126, getWidth() - 24, 15,
                        juce::Justification::centred, false);
        }
        else
        {
            g.setColour (showDropHighlight ? Theme::accentOrange : Theme::textPrimary);
            g.setFont (Theme::makeFont (14.2f, true, 0.03f));
            g.drawText (showDropHighlight ? "RELEASE TO ANALYZE" : "DRAG & DROP AUDIO",
                        12, 106, getWidth() - 24, 20,
                        juce::Justification::centred, false);

            g.setColour (Theme::textSecondary);
            g.setFont (Theme::makeFont (9.8f, false, 0.04f));
            g.drawText (juce::CharPointer_UTF8 (".WAV \xe2\x80\xa2 .MP3 \xe2\x80\xa2 .AIFF \xe2\x80\xa2 .FLAC"),
                        12, 126, getWidth() - 24, 15,
                        juce::Justification::centred, false);
        }

        // Bottom inner status card
        juce::Rectangle<float> fileBox (20.0f, 153.0f, bounds.getWidth() - 40.0f, 48.0f);
        g.setColour (Theme::innerCardBg);
        g.fillRoundedRectangle (fileBox, 6.0f);
        g.setColour (showDropHighlight ? Theme::accentOrange : juce::Colour (0xFFD0D0C8));
        g.drawRoundedRectangle (fileBox, 6.0f, 1.0f);

        juce::Colour dotCol = Theme::accentGreen;
        bool dotActive = true;
        juce::String line1;
        juce::String line2;

        if (isLive)
        {
            dotCol = Theme::accentOrange;
            line1  = "LISTENING TO DAW...";
            line2  = "PASS-THROUGH // 0.0 ms";
        }
        else if (currentStatus == dsp::AnalysisStatus::Analyzing)
        {
            dotCol = Theme::accentOrange;
            line1  = truncateFileName (fileName, 22);
            line2  = "ANALYZING AUDIO...";
        }
        else if (currentStatus == dsp::AnalysisStatus::Ready && fileName.isNotEmpty())
        {
            dotCol = Theme::accentGreen;
            line1  = truncateFileName (fileName, 22);
            line2  = fileSpecs;
        }
        else if (currentStatus == dsp::AnalysisStatus::Error)
        {
            dotCol = Theme::accentOrange;
            line1  = fileName.isNotEmpty() ? truncateFileName (fileName, 22) : "LOAD ERROR";
            line2  = fileSpecs.isNotEmpty() ? fileSpecs : "INVALID AUDIO FILE";
        }
        else
        {
            dotActive = false;
            line1     = "NO AUDIO LOADED";
            line2     = "CLICK OR DROP FILE";
        }

        KameehLookAndFeel::drawLed (g, { fileBox.getX() + 13.0f, fileBox.getY() + 17.0f }, 3.5f, dotCol, dotActive);

        g.setColour (dotActive ? Theme::textPrimary : Theme::textSecondary);
        g.setFont (Theme::makeFont (11.0f, true, 0.01f));
        g.drawText (line1,
                    static_cast<int> (fileBox.getX() + 23.0f),
                    static_cast<int> (fileBox.getY() + 8.0f),
                    static_cast<int> (fileBox.getWidth() - 28.0f),
                    16,
                    juce::Justification::centredLeft, false);

        g.setColour (Theme::textSecondary);
        g.setFont (Theme::makeFont (10.2f, false, 0.02f));
        g.drawText (line2,
                    static_cast<int> (fileBox.getX() + 23.0f),
                    static_cast<int> (fileBox.getY() + 25.0f),
                    static_cast<int> (fileBox.getWidth() - 28.0f),
                    15,
                    juce::Justification::centredLeft, false);
    }

private:
    dsp::OperatingMode  currentMode   { dsp::OperatingMode::Drop };
    dsp::AnalysisStatus currentStatus { dsp::AnalysisStatus::Idle };
    juce::String        fileName;
    juce::String        fileSpecs;
    bool                fileDragOver  { false };

    static juce::String truncateFileName (const juce::String& name, int maxChars)
    {
        if (name.length() <= maxChars)
            return name;

        const int dotIdx = name.lastIndexOfChar ('.');
        if (dotIdx > 0 && (name.length() - dotIdx) <= 6)
        {
            const juce::String ext  = name.substring (dotIdx); // e.g. ".wav"
            const int keepTailStem  = 3;
            const int keepFront     = std::max (4, maxChars - ext.length() - keepTailStem - 3);
            if (keepFront + keepTailStem < dotIdx)
            {
                return name.substring (0, keepFront)
                     + "..."
                     + name.substring (dotIdx - keepTailStem, dotIdx)
                     + ext;
            }
        }

        return name.substring (0, std::max (4, maxChars - 3)) + "...";
    }

    static void drawCassetteIllustration (juce::Graphics& g, juce::Point<float> center, bool isLive)
    {
        const juce::Colour inkCol { 0xFF383836 };
        const juce::Colour orangeCol = Theme::accentOrange;

        const float bodyW = 72.0f;
        const float bodyH = 46.0f;
        juce::Rectangle<float> body (center.x - bodyW * 0.5f, center.y - bodyH * 0.5f, bodyW, bodyH);

        g.setColour (juce::Colour (0xFFF4F4F0));
        g.fillRoundedRectangle (body, 4.5f);
        g.setColour (inkCol);
        g.drawRoundedRectangle (body, 4.5f, 2.2f);

        auto labelRect = body.reduced (5.5f, 5.5f).withTrimmedBottom (7.0f);
        g.setColour (juce::Colour (0xFFF5F5F1));
        g.fillRoundedRectangle (labelRect, 2.0f);

        auto orangeStripe = labelRect.withTop (labelRect.getY() + labelRect.getHeight() * 0.55f);
        g.setColour (isLive ? Theme::accentGreen : orangeCol);
        g.fillRect (orangeStripe);

        g.setColour (inkCol);
        g.drawRoundedRectangle (labelRect, 2.0f, 1.35f);

        juce::Rectangle<float> reelPill (center.x - 20.0f, labelRect.getCentreY() - 6.5f, 40.0f, 13.0f);
        g.setColour (inkCol);
        g.fillRoundedRectangle (reelPill, 6.5f);

        const float spoolR = 4.2f;
        for (float dx : { -11.5f, 11.5f })
        {
            const juce::Point<float> sc (center.x + dx, reelPill.getCentreY());
            g.setColour (juce::Colour (0xFFF4F4F0));
            g.fillEllipse (sc.x - spoolR, sc.y - spoolR, spoolR * 2.0f, spoolR * 2.0f);
            g.setColour (inkCol);
            g.fillEllipse (sc.x - 1.4f, sc.y - 1.4f, 2.8f, 2.8f);
        }

        g.setColour (juce::Colour (0xFF8C8C86));
        g.fillRect (juce::Rectangle<float> (center.x - 4.0f, reelPill.getCentreY() - 2.2f, 8.0f, 4.4f));

        juce::Path trap;
        const float trapBotY = body.getBottom() - 1.0f;
        const float trapTopY = trapBotY - 8.5f;
        trap.startNewSubPath (center.x - 21.0f, trapBotY);
        trap.lineTo (center.x - 16.5f, trapTopY);
        trap.lineTo (center.x + 16.5f, trapTopY);
        trap.lineTo (center.x + 21.0f, trapBotY);
        g.setColour (inkCol);
        g.strokePath (trap, juce::PathStrokeType (1.6f));

        g.fillEllipse (center.x - 11.0f, trapTopY + 3.2f, 2.5f, 2.5f);
        g.fillEllipse (center.x + 8.5f,  trapTopY + 3.2f, 2.5f, 2.5f);

        const float leftHeights[] = { 10.0f, 5.5f, 13.5f, 7.5f, 3.8f, 1.3f };
        for (int i = 0; i < 6; ++i)
        {
            const float x = body.getX() - 7.5f - static_cast<float> (i) * 4.2f;
            const float h = leftHeights[i];
            g.setColour (inkCol);
            g.drawLine (x, center.y - h, x, center.y + h, 2.1f);
        }

        const float rightHeights[] = { 8.5f, 14.0f, 7.5f, 11.5f, 4.8f, 1.3f };
        for (int i = 0; i < 6; ++i)
        {
            const float x = body.getRight() + 7.5f + static_cast<float> (i) * 4.2f;
            const float h = rightHeights[i];
            g.setColour (orangeCol);
            g.drawLine (x, center.y - h, x, center.y + h, 2.1f);
        }
    }
};

} // namespace kameeh::ui
