#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI guiInit;

    juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile ("kameeh_phase1_editor.png");
    if (argc > 1)
        outFile = juce::File (juce::String::fromUTF8 (argv[1]));

    KameehAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
        return 1;

    // Render 2x Retina snapshot directly from JUCE's vector Graphics pipeline
    const auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);

    juce::PNGImageFormat pngFormat;
    outFile.getParentDirectory().createDirectory();
    if (outFile.existsAsFile())
        outFile.deleteFile();

    juce::FileOutputStream stream (outFile);
    if (! stream.openedOk())
        return 2;

    if (! pngFormat.writeImageToStream (snapshot, stream))
        return 3;

    // Also optionally save LIVE mode preview if a second output path is given
    if (argc > 2)
    {
        juce::File liveFile (juce::String::fromUTF8 (argv[2]));
        processor.getAnalysisState().mode = kameeh::dsp::OperatingMode::Live;
        std::unique_ptr<juce::AudioProcessorEditor> liveEditor (processor.createEditor());
        const auto liveSnapshot = liveEditor->createComponentSnapshot (liveEditor->getLocalBounds(), true, 2.0f);

        liveFile.getParentDirectory().createDirectory();
        if (liveFile.existsAsFile())
            liveFile.deleteFile();

        juce::FileOutputStream liveStream (liveFile);
        if (liveStream.openedOk())
            pngFormat.writeImageToStream (liveSnapshot, liveStream);
    }

    return 0;
}
