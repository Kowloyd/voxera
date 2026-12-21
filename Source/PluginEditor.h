// VOXERA – plug-in editor (resizable 50 %–150 %, high-DPI, fully parameter-bound)
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "GUI/Panels.h"

class VoxeraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoxeraEditor (VoxeraProcessor&);
    ~VoxeraEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    void showTab (int t);
    void setZoom (float z);

private:
    void timerCallback() override;

    VoxeraProcessor& proc;
    vox::ui::VoxLookAndFeel lnf;
    vox::ui::Ctx ctx;
    juce::Component content;
    std::unique_ptr<vox::ui::Header> header;
    std::unique_ptr<vox::ui::Page> pages[6];
    int currentTab = 0;
    juce::TooltipWindow tooltips { this, 600 };
    int learnRepaintCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxeraEditor)
};
