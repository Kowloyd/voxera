// VOXERA – developer tool: renders the editor pages to PNG files without a host (for docs / CI previews).
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    VoxeraProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    if (argc > 2) proc.presets->loadFactory (juce::String (argv[2]).getIntValue());
    juce::Thread::sleep (6000); // let the sample loader render the sets
    juce::AudioBuffer<float> buf (2, 512);
    for (int b = 0; b < 160; ++b)
    {
        juce::MidiBuffer mb;
        if (b == 0) for (int n : { 50, 57, 62, 65 }) mb.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        proc.processBlock (buf, mb);
    }
    std::unique_ptr<VoxeraEditor> ed (dynamic_cast<VoxeraEditor*> (proc.createEditor()));
    ed->setZoom (1.0f);
    const char* names[6] = { "main", "sources", "modulation", "effects", "sequencer", "presets" };
    for (int t = 0; t < 6; ++t)
    {
        ed->showTab (t);
        for (int k = 0; k < 8; ++k) { juce::MidiBuffer mb; proc.processBlock (buf, mb); juce::MessageManager::getInstance()->runDispatchLoopUntil (40); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::PNGImageFormat png;
        auto f = outDir.getChildFile (juce::String ("voxera_gui_") + names[t] + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        png.writeImageToStream (img, os);
    }
    ed.reset();
    return 0;
}
