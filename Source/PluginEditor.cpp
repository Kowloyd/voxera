#include "PluginEditor.h"

using namespace vox::ui;

VoxeraEditor::VoxeraEditor (VoxeraProcessor& p) : AudioProcessorEditor (&p), proc (p), ctx (p)
{
    setLookAndFeel (&lnf);
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf);
    addAndMakeVisible (content);
    content.setSize (kBaseW, kBaseH);

    header = std::make_unique<Header> (ctx, [this] (int t) { showTab (t); }, [this] (float z) { setZoom (z); });
    content.addAndMakeVisible (*header);
    pages[0] = std::make_unique<MainPage> (ctx);
    pages[1] = std::make_unique<SourcesPage> (ctx);
    pages[2] = std::make_unique<ModulationPage> (ctx);
    pages[3] = std::make_unique<EffectsPage> (ctx);
    pages[4] = std::make_unique<SequencerPage> (ctx);
    pages[5] = std::make_unique<PresetsPage> (ctx);
    for (auto& pg : pages)
    {
        content.addChildComponent (*pg);
        pg->setBounds (0, kHeaderH, kBaseW, kBaseH - kHeaderH);
    }
    header->setBounds (0, 0, kBaseW, kHeaderH);
    if (auto* pp = dynamic_cast<PresetsPage*> (pages[5].get())) pp->onSaveRequest = [this] { header->savePresetDialog(); };
    showTab (0);

    setResizable (true, true);
    setResizeLimits (kBaseW / 2, kBaseH / 2, kBaseW * 3 / 2, kBaseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) kBaseW / (double) kBaseH);
    const float z = proc.getUiScale();
    setSize ((int) std::lround (kBaseW * z), (int) std::lround (kBaseH * z));
    startTimerHz (30);
}

VoxeraEditor::~VoxeraEditor()
{
    stopTimer();
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void VoxeraEditor::showTab (int t)
{
    currentTab = juce::jlimit (0, 5, t);
    for (int i = 0; i < 6; ++i) pages[i]->setVisible (i == currentTab);
    header->setTab (currentTab);
    if (currentTab == 5) if (auto* pp = dynamic_cast<PresetsPage*> (pages[5].get())) pp->refreshList();
}

void VoxeraEditor::setZoom (float z)
{
    z = juce::jlimit (0.5f, 1.5f, z);
    proc.setUiScale (z);
    setSize ((int) std::lround (kBaseW * z), (int) std::lround (kBaseH * z));
}

void VoxeraEditor::paint (juce::Graphics& g) { g.fillAll (colours::panelDeep); }

void VoxeraEditor::resized()
{
    const float s = (float) getWidth() / (float) kBaseW;
    content.setTransform (juce::AffineTransform::scale (s));
    proc.setUiScale (s);
}

void VoxeraEditor::timerCallback()
{
    header->tick();
    pages[currentTab]->tick();
    // refresh captions while waiting for / after a MIDI-learn assignment
    if (proc.midiLearn.consumeLearnedFlag() || (proc.midiLearn.learningParam() >= 0 && ++learnRepaintCounter % 10 == 0))
        content.repaint();
}
