// VOXERA – parameter-bound controls (every control is attached to a real parameter)
#pragma once
#include "LookAndFeel.h"
#include "../PluginProcessor.h"

namespace vox::ui
{
/** Shared context handed to every control. */
struct Ctx
{
    VoxeraProcessor& proc;
    juce::AudioProcessorValueTreeState& apvts;
    explicit Ctx (VoxeraProcessor& p) : proc (p), apvts (p.apvts) {}
};

/** Right-click menu: MIDI learn / clear / reset, used by all parameter controls. */
void showParamMenu (Ctx& ctx, int paramIndex, juce::Component* target);

/** Rotary knob with caption and value read-out. */
class Knob : public juce::Component, private juce::Slider::Listener
{
public:
    enum Style { Dark, Ivory, Mini };
    Knob (Ctx& c, int paramIndex, juce::String caption = {}, Style style = Dark);
    ~Knob() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void setCaption (const juce::String& s) { caption = s; repaint(); }
    juce::Slider& getSlider() noexcept { return slider; }
    int getParamIndex() const noexcept { return param; }
    void setCaptionAbove (bool b) { captionAbove = b; resized(); }

private:
    class Dial : public juce::Slider
    {
    public:
        Dial (Knob& o) : owner (o) {}
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseUp (e); }
        void mouseEnter (const juce::MouseEvent& e) override { owner.hover = true; owner.repaint(); juce::Slider::mouseEnter (e); }
        void mouseExit (const juce::MouseEvent& e) override { owner.hover = false; owner.repaint(); juce::Slider::mouseExit (e); }
        Knob& owner;
    };
    void sliderValueChanged (juce::Slider*) override { repaint(); }
    void sliderDragStarted (juce::Slider*) override { dragging = true; repaint(); }
    void sliderDragEnded (juce::Slider*) override { dragging = false; repaint(); }

    Ctx& ctx;
    int param;
    juce::String caption;
    Style style;
    Dial slider { *this };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    bool hover = false, dragging = false, captionAbove = false;
    friend class Dial;
};

/** Vertical fader (envelopes). */
class Fader : public juce::Component
{
public:
    Fader (Ctx& c, int paramIndex, juce::String caption);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    class S : public juce::Slider
    {
    public:
        S (Fader& f) : owner (f) {}
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { showParamMenu (owner.ctx, owner.param, this); return; }
            juce::Slider::mouseDown (e);
        }
        Fader& owner;
    };
    Ctx& ctx;
    int param;
    juce::String caption;
    S slider { *this };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

/** On/off control: LED button or metal switch. */
class Toggle : public juce::Component
{
public:
    Toggle (Ctx& c, int paramIndex, juce::String text, bool metalSwitch = false);
    void resized() override { button.setBounds (getLocalBounds()); }
    juce::ToggleButton& getButton() noexcept { return button; }

private:
    class B : public juce::ToggleButton
    {
    public:
        B (Toggle& t) : owner (t) {}
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { showParamMenu (owner.ctx, owner.param, this); return; }
            juce::ToggleButton::mouseDown (e);
        }
        Toggle& owner;
    };
    Ctx& ctx;
    int param;
    B button { *this };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

/** Choice selector with optional caption. */
class Choice : public juce::Component
{
public:
    Choice (Ctx& c, int paramIndex, juce::String caption = {});
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::ComboBox& getBox() noexcept { return box; }

private:
    Ctx& ctx;
    int param;
    juce::String caption;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

/** Vertical selector switch (like a rotary range switch drawn as a lever), for short choice lists. */
class SelectorSwitch : public juce::Component, public juce::SettableTooltipClient, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    SelectorSwitch (Ctx& c, int paramIndex, juce::StringArray labels, juce::Array<int> values);
    ~SelectorSwitch() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    int currentRow() const;
    Ctx& ctx;
    int param;
    juce::StringArray labels;
    juce::Array<int> values;
};

/** Generic grid of controls generated from parameter indices (knob / toggle / choice by kind). */
class ParamGrid : public juce::Component
{
public:
    ParamGrid (Ctx& c, const juce::Array<int>& paramIndices, int columns, Knob::Style style = Knob::Dark);
    void resized() override;
    int getNumRows() const noexcept { return (items.size() + columns - 1) / columns; }

private:
    juce::OwnedArray<juce::Component> items;
    int columns;
};

/** Caption for a parameter without the engine prefix ("E2 Cutoff" → "Cutoff"). */
juce::String shortName (int paramIndex);

/** A titled panel with subtle frame. */
class Section : public juce::Component
{
public:
    explicit Section (juce::String t) : title (std::move (t)) {}
    void paint (juce::Graphics& g) override;
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (10).withTrimmedTop (18); }
    juce::String title;
    juce::Colour tint { colours::accent };
};
} // namespace vox::ui
