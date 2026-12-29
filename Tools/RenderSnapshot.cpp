#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/AudioFileAnalyzer.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI guiInit;

    juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile ("kameeh_phase2_idle.png");
    if (argc > 1)
        outFile = juce::File (juce::String::fromUTF8 (argv[1]));

    KameehAudioProcessor processor;

    // Optional second arg: analyze a real audio file before taking the snapshot
    if (argc > 2)
    {
        const juce::File audioToAnalyze (juce::String::fromUTF8 (argv[2]));
        if (audioToAnalyze.existsAsFile())
        {
            const auto result = kameeh::dsp::AudioFileAnalyzer::analyzeFileSync (audioToAnalyze);
            processor.getAnalysisState().applyResult (result);
        }
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    if (editor == nullptr)
        return 1;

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

    return 0;
}
