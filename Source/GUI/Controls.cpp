#include "Controls.h"

namespace vox::ui
{
juce::String shortName (int p)
{
    juce::String n (paramDef (p).name);
    for (const char* pre : { "E1 ", "E2 ", "E3 ", "Osc1 ", "Osc2 ", "Osc3 ", "LFO1 ", "LFO2 ", "LFO3 ", "LFO4 ", "Env1 ", "Env2 ", "Env3 ",
                             "Reverb ", "Delay ", "Tape ", "Chorus ", "Flanger ", "Phaser ", "Saturation ", "Distortion ", "Crusher ",
                             "Stutter ", "Glitch ", "Drift ", "Granular ", "Comp ", "Master ", "Arp ", "Seq " })
        if (n.startsWith (pre)) { n = n.substring ((int) strlen (pre)); break; }
    return n;
}

void showParamMenu (Ctx& ctx, int paramIndex, juce::Component* target)
{
    juce::PopupMenu m;
    auto& learn = ctx.proc.midiLearn;
    const int cc = learn.ccForParam (paramIndex);
    m.addSectionHeader (paramDef (paramIndex).name);
    m.addItem (1, learn.learningParam() == paramIndex ? "Waiting for MIDI CC... (cancel)" : "MIDI Learn");
    m.addItem (2, cc >= 0 ? "Clear MIDI CC " + juce::String (cc) : "Clear MIDI mapping", cc >= 0);
    m.addSeparator();
    m.addItem (3, "Reset to default");
    juce::Component::SafePointer<juce::Component> safe (target);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [&ctx, paramIndex, safe] (int r)
    {
        auto& l = ctx.proc.midiLearn;
        if (r == 1) { if (l.learningParam() == paramIndex) l.cancelLearning(); else l.startLearning (paramIndex); }
        else if (r == 2) l.clearParam (paramIndex);
        else if (r == 3)
        {
            auto* p = ctx.proc.params[(size_t) paramIndex];
            p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture();
        }
        if (safe) safe->repaint();
    });
}

// ------------------------------------------------------------------ Knob
Knob::Knob (Ctx& c, int p, juce::String cap, Style st) : ctx (c), param (p), caption (std::move (cap)), style (st)
{
    if (caption.isEmpty()) caption = shortName (p);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    slider.setMouseDragSensitivity (220);
    slider.setVelocityBasedMode (false);
    slider.setDoubleClickReturnValue (true, ctx.proc.params[(size_t) p]->convertFrom0to1 (ctx.proc.params[(size_t) p]->getDefaultValue()));
    slider.getProperties().set ("ivory", style == Ivory);
    slider.getProperties().set ("mini", style == Mini);
    slider.getProperties().set ("bipolar", paramDef (p).minV < 0.0f && paramDef (p).maxV > 0.0f);
    slider.setPopupMenuEnabled (false);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.apvts, paramDef (p).id, slider);
    slider.addListener (this);
    slider.setTooltip (juce::String (paramDef (p).name) + "  (double-click: default, right-click: MIDI learn)");
}

Knob::~Knob() { slider.removeListener (this); }

void Knob::Dial::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParamMenu (owner.ctx, owner.param, this); return; }
    juce::Slider::mouseDown (e);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    const int capH = style == Mini ? 13 : 15;
    if (captionAbove) r.removeFromTop (capH); else r.removeFromBottom (capH);
    slider.setBounds (r);
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const int capH = style == Mini ? 13 : 15;
    auto capArea = captionAbove ? r.removeFromTop ((float) capH) : r.removeFromBottom ((float) capH);
    const bool learning = ctx.proc.midiLearn.learningParam() == param;
    juce::String text = caption;
    if (hover || dragging) text = ctx.proc.params[(size_t) param]->getCurrentValueAsText();
    g.setColour (learning ? colours::accent : (hover || dragging ? colours::text : colours::text.withAlpha (0.8f)));
    g.setFont (style == Mini ? Fonts::bold (10.0f) : Fonts::bold (11.0f));
    g.drawFittedText (learning ? juce::String ("LEARN...") : text.toUpperCase(), capArea.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    const int cc = ctx.proc.midiLearn.ccForParam (param);
    if (cc >= 0)
    {
        g.setFont (Fonts::regular (8.5f));
        g.setColour (colours::accent2);
        g.drawText ("CC" + juce::String (cc), getLocalBounds().removeFromTop (10), juce::Justification::topRight);
    }
}

// ------------------------------------------------------------------ Fader
Fader::Fader (Ctx& c, int p, juce::String cap) : ctx (c), param (p), caption (std::move (cap))
{
    slider.setSliderStyle (juce::Slider::LinearVertical);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setDoubleClickReturnValue (true, ctx.proc.params[(size_t) p]->convertFrom0to1 (ctx.proc.params[(size_t) p]->getDefaultValue()));
    slider.setPopupDisplayEnabled (true, true, nullptr);
    slider.setPopupMenuEnabled (false);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.apvts, paramDef (p).id, slider);
    slider.setTooltip (paramDef (p).name);
}

void Fader::resized() { slider.setBounds (getLocalBounds().withTrimmedBottom (14)); }

void Fader::paint (juce::Graphics& g)
{
    g.setColour (colours::textDim);
    g.setFont (Fonts::bold (10.0f));
    g.drawText (caption, getLocalBounds().removeFromBottom (13), juce::Justification::centred);
}

// ------------------------------------------------------------------ Toggle
Toggle::Toggle (Ctx& c, int p, juce::String text, bool metal) : ctx (c), param (p)
{
    button.setButtonText (text);
    button.getProperties().set ("style", metal ? "switch" : "led");
    button.setTooltip (paramDef (p).name);
    addAndMakeVisible (button);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ctx.apvts, paramDef (p).id, button);
}

// ------------------------------------------------------------------ Choice
Choice::Choice (Ctx& c, int p, juce::String cap) : ctx (c), param (p), caption (std::move (cap))
{
    const ParamDef& d = paramDef (p);
    for (int k = 0; d.choices[k] != nullptr; ++k) box.addItem (d.choices[k], k + 1);
    box.setTooltip (d.name);
    addAndMakeVisible (box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (ctx.apvts, d.id, box);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    if (caption.isNotEmpty()) r.removeFromTop (14);
    box.setBounds (r.withSizeKeepingCentre (r.getWidth(), std::min (r.getHeight(), 24)));
}

void Choice::paint (juce::Graphics& g)
{
    if (caption.isEmpty()) return;
    g.setColour (colours::textDim);
    g.setFont (Fonts::bold (10.0f));
    g.drawText (caption.toUpperCase(), getLocalBounds().removeFromTop (13), juce::Justification::centredLeft);
}

// ------------------------------------------------------------------ SelectorSwitch
SelectorSwitch::SelectorSwitch (Ctx& c, int p, juce::StringArray l, juce::Array<int> v) : ctx (c), param (p), labels (std::move (l)), values (std::move (v))
{
    ctx.apvts.addParameterListener (paramDef (p).id, this);
    setTooltip (juce::String (paramDef (p).name));
}
SelectorSwitch::~SelectorSwitch() { ctx.apvts.removeParameterListener (paramDef (param).id, this); }

int SelectorSwitch::currentRow() const
{
    const int v = (int) std::lround (ctx.proc.params[(size_t) param]->convertFrom0to1 (ctx.proc.params[(size_t) param]->getValue()));
    return values.indexOf (v);
}

void SelectorSwitch::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const int n = labels.size();
    const float rowH = r.getHeight() / (float) n;
    const float railX = r.getX() + 9.0f;
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (railX - 2.5f, r.getY() + rowH * 0.5f - 6, 5.0f, rowH * (float) (n - 1) + 12, 2.5f);
    const int cur = currentRow();
    for (int i = 0; i < n; ++i)
    {
        const float cy = r.getY() + rowH * ((float) i + 0.5f);
        g.setColour (colours::line);
        g.drawLine (railX + 5, cy, railX + 12, cy, 1.0f);
        g.setColour (i == cur ? colours::text : colours::textDim);
        g.setFont (Fonts::bold (10.5f));
        g.drawText (labels[i], juce::Rectangle<float> (railX + 16, cy - 8, r.getWidth() - 26, 16), juce::Justification::centredLeft);
    }
    if (cur >= 0)
    {
        const float cy = r.getY() + rowH * ((float) cur + 0.5f);
        auto cap = juce::Rectangle<float> (railX - 8, cy - 8, 16, 16);
        juce::ColourGradient grad (juce::Colour (0xffa8a6a1), cap.getX(), cap.getY(), juce::Colour (0xff53524f), cap.getRight(), cap.getBottom(), false);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (cap.translated (0.6f, 1.8f));
        g.setGradientFill (grad); g.fillEllipse (cap);
        g.setColour (colours::accent); g.fillEllipse (cap.withSizeKeepingCentre (4, 4));
    }
}

void SelectorSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParamMenu (ctx, param, this); return; }
    const int n = labels.size();
    const int row = juce::jlimit (0, n - 1, (int) ((float) e.y / ((float) getHeight() / (float) n)));
    auto* p = ctx.proc.params[(size_t) param];
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) values[row]));
    p->endChangeGesture();
}

// ------------------------------------------------------------------ ParamGrid
ParamGrid::ParamGrid (Ctx& c, const juce::Array<int>& ids, int cols, Knob::Style style) : columns (std::max (1, cols))
{
    for (int p : ids)
    {
        juce::Component* comp = nullptr;
        switch (paramDef (p).kind)
        {
            case PKind::Bool:   comp = new Toggle (c, p, shortName (p).toUpperCase()); break;
            case PKind::Choice: comp = new Choice (c, p, shortName (p)); break;
            default:            comp = new Knob (c, p, shortName (p), style); break;
        }
        items.add (comp);
        addAndMakeVisible (comp);
    }
}

void ParamGrid::resized()
{
    const int rows = getNumRows();
    if (rows == 0) return;
    const float cw = (float) getWidth() / (float) columns, rh = (float) getHeight() / (float) rows;
    for (int i = 0; i < items.size(); ++i)
    {
        const int row = i / columns, col = i % columns;
        auto cell = juce::Rectangle<float> ((float) col * cw, (float) row * rh, cw, rh).reduced (3.0f).toNearestInt();
        auto* comp = items[i];
        if (dynamic_cast<Toggle*> (comp) != nullptr) cell = cell.withSizeKeepingCentre (cell.getWidth(), std::min (cell.getHeight(), 22));
        else if (dynamic_cast<Choice*> (comp) != nullptr) cell = cell.withSizeKeepingCentre (cell.getWidth(), std::min (cell.getHeight(), 40));
        comp->setBounds (cell);
    }
}

// ------------------------------------------------------------------ Section
void Section::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (colours::line.withAlpha (0.7f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    g.setColour (tint);
    g.fillRoundedRectangle (r.getX() + 10, r.getY() + 9, 3, 10, 1.5f);
    g.setColour (colours::text.withAlpha (0.9f));
    g.setFont (Fonts::bold (11.0f).withExtraKerningFactor (0.1f));
    g.drawText (title.toUpperCase(), juce::Rectangle<float> (r.getX() + 18, r.getY() + 4, r.getWidth() - 24, 20), juce::Justification::centredLeft);
}
} // namespace vox::ui
