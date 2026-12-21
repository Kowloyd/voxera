// VOXERA – editor pages: Main, Sources, Modulation, Effects, Sequencer, Presets + header
#pragma once
#include "Visuals.h"

namespace vox::ui
{
constexpr int kBaseW = 1280, kBaseH = 760, kHeaderH = 52;

class Page : public juce::Component
{
public:
    virtual void tick() {}
};

/** Static, cached artwork behind the main page (panel, wood cheeks, screws, labels). */
class MainBackdrop : public juce::Component
{
public:
    MainBackdrop() { setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
};

class MainPage : public Page
{
public:
    explicit MainPage (Ctx& c);
    void resized() override;
    void tick() override;

private:
    Ctx& ctx;
    MainBackdrop backdrop;
    // filter (master)
    Toggle mfOn;
    SelectorSwitch mfType;
    Knob mfCutoff, mfReso, mfDrive;
    // voice
    Knob ooze, motion, spread;
    // centre
    VowelOrb orb;
    Toggle e1On, e2On, e3On;
    // fx
    Knob verb, echo, stutter;
    Toggle stutterOn;
    // style
    Knob mode, glide, width;
    // layer mixer
    juce::OwnedArray<Knob> mixKnobs;
    juce::OwnedArray<Toggle> mixToggles;
    Toggle ampLink;
    // bottom
    juce::OwnedArray<Fader> filterEnv, ampEnv;
    Toggle arpOn;
    Knob arpRate, arpSwing, arpGate, arpOct;
    Choice arpMode;
};

class SourcesPage : public Page
{
public:
    explicit SourcesPage (Ctx& c);
    void resized() override;
    void tick() override;

private:
    Ctx& ctx;
    Section s1 { "Engine 1 - Analog Synth" }, s2 { "Engine 2 - Vocal Sampler" }, s3 { "Engine 3 - Formant Morph" };
    juce::OwnedArray<ParamGrid> grids;
    juce::OwnedArray<Section> subs;
    WaveformView waveA, waveB;
    juce::TextButton loadUser1 { "Load User Sample 1..." }, loadUser2 { "Load User Sample 2..." };
    std::unique_ptr<juce::FileChooser> chooser;
    void loadUser (int slot);
};

class ModulationPage : public Page
{
public:
    explicit ModulationPage (Ctx& c);
    void resized() override;
    void tick() override;

private:
    Ctx& ctx;
    juce::OwnedArray<Section> lfoSections, envSections;
    juce::OwnedArray<ParamGrid> lfoGrids, envGrids;
    juce::OwnedArray<StepBars> lfoSteps;
    juce::OwnedArray<LfoScope> lfoScopes;
    Section matrixSection { "Modulation Matrix - 16 slots" };
    struct Row
    {
        std::unique_ptr<Toggle> on;
        std::unique_ptr<Choice> src, dst, pol, curve;
        std::unique_ptr<juce::Slider> amt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amtAtt;
    };
    std::vector<Row> rows;
    ModGraph graph;
    int graphCounter = 0;
};

class EffectsPage : public Page
{
public:
    explicit EffectsPage (Ctx& c);
    void resized() override;

private:
    Ctx& ctx;
    Section routing { "Routing" };
    Choice route;
    juce::OwnedArray<Choice> slots;
    juce::OwnedArray<Section> cards;
    juce::OwnedArray<Toggle> onButtons;
    juce::OwnedArray<ParamGrid> grids;
};

class SequencerPage : public Page
{
public:
    explicit SequencerPage (Ctx& c);
    void resized() override;
    void tick() override;

private:
    Ctx& ctx;
    Section arpSection { "Arpeggiator" }, seqSection { "16-Step Modulation Sequencer" };
    ParamGrid arpGrid, seqGrid;
    StepBars values, probs;
    RatchetRow ratchets;
    juce::TextButton store[4], recall[4];
};

class PresetsPage : public Page, private juce::ListBoxModel, private juce::TextEditor::Listener
{
public:
    explicit PresetsPage (Ctx& c);
    void resized() override;
    void paint (juce::Graphics&) override;
    void refreshList();
    void tick() override;
    std::function<void()> onSaveRequest;

private:
    int getNumRows() override { return visible.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void textEditorTextChanged (juce::TextEditor&) override { refreshList(); }
    int selectedEntry() const;
    void showMessage (const juce::String& m);

    Ctx& ctx;
    juce::ListBox list { "presets", this };
    juce::ComboBox category;
    juce::TextEditor search;
    juce::TextButton bLoad { "Load" }, bSave { "Save As..." }, bRename { "Rename..." }, bDelete { "Delete" },
                     bDuplicate { "Duplicate" }, bImport { "Import..." }, bExport { "Export..." }, bFav { "Favourite" },
                     bInit { "Init Patch" }, bFolder { "Open User Folder" };
    juce::Label info;
    juce::Array<int> visible;
    std::unique_ptr<juce::FileChooser> chooser;
    int lastCounter = -1;
};

/** Top bar: logo, preset browser, MIDI LED, tabs, master volume and meter, zoom. */
class Header : public juce::Component
{
public:
    Header (Ctx& c, std::function<void (int)> onTab, std::function<void (float)> onZoom);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
    void setTab (int t);
    void savePresetDialog();

private:
    void showPresetMenu();
    Ctx& ctx;
    std::function<void (int)> tabChanged;
    std::function<void (float)> zoomChanged;
    juce::TextButton prev { "<" }, next { ">" }, presetName, save { "SAVE" }, userBank { "USER" };
    juce::TextButton tabs[6];
    Knob masterVol;
    StereoMeter meter;
    MidiLed midi;
    juce::ComboBox zoom;
    int lastCounter = -1;
};
} // namespace vox::ui
