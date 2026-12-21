// VOXERA – design system: colours, typography, hardware-style controls
#pragma once
#include <JuceHeader.h>

namespace vox::ui
{
namespace colours
{
const juce::Colour panel      { 0xff1f1f22 };
const juce::Colour panelDeep  { 0xff161618 };
const juce::Colour panelLight { 0xff2a2a2e };
const juce::Colour line       { 0xff3a3a3f };
const juce::Colour text       { 0xffdcd9d2 };
const juce::Colour textDim    { 0xff8d8a85 };
const juce::Colour accent     { 0xffee6a58 }; // VOXERA ember
const juce::Colour accent2    { 0xff7fd1bf }; // modulation teal
const juce::Colour ivory      { 0xffe9e6e0 };
const juce::Colour knobDark   { 0xff2b2b2f };
const juce::Colour woodDark   { 0xff3b2416 };
const juce::Colour woodLight  { 0xff6e4529 };
} // namespace colours

struct Fonts
{
    static juce::Font regular (float h);
    static juce::Font bold (float h);
    static juce::Font display (float h);
};

class VoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VoxLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                        int thumbSize, bool over, bool down) override;

    static void drawScrew (juce::Graphics&, juce::Point<float> c, float r);
    static void drawWood (juce::Graphics&, juce::Rectangle<float> r, int seed);
    static void drawPanelBackground (juce::Graphics&, juce::Rectangle<float> r);
    static void drawSectionLabel (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, juce::Justification j = juce::Justification::centred);

private:
    juce::Typeface::Ptr tfRegular, tfBold, tfDisplay;
};
} // namespace vox::ui
