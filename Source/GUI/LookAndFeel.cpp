#include "LookAndFeel.h"
#include "BinaryData.h"

namespace vox::ui
{
static juce::Typeface::Ptr typefaceRegular()
{
    static juce::Typeface::Ptr t = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_otf, BinaryData::InterRegular_otfSize);
    return t;
}
static juce::Typeface::Ptr typefaceBold()
{
    static juce::Typeface::Ptr t = juce::Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_otf, BinaryData::InterSemiBold_otfSize);
    return t;
}
static juce::Typeface::Ptr typefaceDisplay()
{
    static juce::Typeface::Ptr t = juce::Typeface::createSystemTypefaceFor (BinaryData::InterDisplayBlack_otf, BinaryData::InterDisplayBlack_otfSize);
    return t;
}

juce::Font Fonts::regular (float h) { return juce::Font (juce::FontOptions (typefaceRegular()).withHeight (h)); }
juce::Font Fonts::bold (float h)    { return juce::Font (juce::FontOptions (typefaceBold()).withHeight (h)); }
juce::Font Fonts::display (float h) { return juce::Font (juce::FontOptions (typefaceDisplay()).withHeight (h)); }

VoxLookAndFeel::VoxLookAndFeel()
{
    tfRegular = typefaceRegular(); tfBold = typefaceBold(); tfDisplay = typefaceDisplay();
    using namespace colours;
    setColour (juce::ResizableWindow::backgroundColourId, panelDeep);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, panelDeep);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::arrowColourId, textDim);
    setColour (juce::PopupMenu::backgroundColourId, panelDeep);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, panelLight);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::TextEditor::backgroundColourId, panelDeep);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
    setColour (juce::TextEditor::outlineColourId, line);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::CaretComponent::caretColourId, accent);
    setColour (juce::ListBox::backgroundColourId, panelDeep);
    setColour (juce::ScrollBar::thumbColourId, line);
    setColour (juce::AlertWindow::backgroundColourId, panel);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::AlertWindow::outlineColourId, line);
    setColour (juce::TooltipWindow::backgroundColourId, panelDeep);
    setColour (juce::TooltipWindow::textColourId, text);
}

juce::Typeface::Ptr VoxLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    return f.isBold() ? tfBold : tfRegular;
}

// ------------------------------------------------------------------ knobs
void VoxLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    using namespace colours;
    const bool ivoryKnob = s.getProperties().getWithDefault ("ivory", false);
    const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
    const bool mini = s.getProperties().getWithDefault ("mini", false);
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float size = std::min (area.getWidth(), area.getHeight());
    auto c = area.getCentre();
    const float ringR = size * 0.5f;
    const float bodyR = ringR * (mini ? 0.72f : 0.78f);
    const float angle = start + pos * (end - start);

    // value ring
    juce::Path track;
    track.addCentredArc (c.x, c.y, ringR - 1.5f, ringR - 1.5f, 0.0f, start, end, true);
    g.setColour (line);
    g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (s.isEnabled())
    {
        const float from = bipolar ? (start + end) * 0.5f : start;
        juce::Path val;
        val.addCentredArc (c.x, c.y, ringR - 1.5f, ringR - 1.5f, 0.0f, std::min (from, angle), std::max (from, angle), true);
        g.setColour (s.getProperties().getWithDefault ("modColour", false) ? accent2 : accent);
        g.strokePath (val, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - bodyR + 1.5f, c.y - bodyR + 3.0f, bodyR * 2.0f, bodyR * 2.0f);

    // body
    const juce::Colour base = ivoryKnob ? ivory : knobDark;
    juce::ColourGradient grad (base.brighter (ivoryKnob ? 0.15f : 0.35f), c.x - bodyR * 0.6f, c.y - bodyR * 0.8f,
                               base.darker (ivoryKnob ? 0.35f : 0.6f), c.x + bodyR * 0.6f, c.y + bodyR, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    // subtle facets (machined look)
    g.setColour ((ivoryKnob ? juce::Colours::black : juce::Colours::white).withAlpha (0.05f));
    for (int k = 0; k < 3; ++k)
    {
        juce::Path facet;
        const float a = angle + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
        facet.addPieSegment (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2, a, a + 0.6f, 0.0f);
        g.fillPath (facet);
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // pointer
    const float pr0 = bodyR * 0.38f, pr1 = bodyR * 0.88f;
    const juce::Point<float> p0 (c.x + pr0 * std::sin (angle), c.y - pr0 * std::cos (angle));
    const juce::Point<float> p1 (c.x + pr1 * std::sin (angle), c.y - pr1 * std::cos (angle));
    g.setColour (ivoryKnob ? juce::Colour (0xff2a2a2e) : juce::Colours::white.withAlpha (s.isEnabled() ? 0.95f : 0.4f));
    g.drawLine ({ p0, p1 }, std::max (2.0f, bodyR * 0.11f));
}

void VoxLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                       juce::Slider::SliderStyle style, juce::Slider& s)
{
    using namespace colours;
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    if (style == juce::Slider::LinearVertical)
    {
        const float cx = r.getCentreX();
        auto slot = juce::Rectangle<float> (cx - 2.5f, r.getY() + 4.0f, 5.0f, r.getHeight() - 8.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.fillRoundedRectangle (slot, 2.5f);
        g.setColour (accent.withAlpha (0.7f));
        g.fillRoundedRectangle (slot.withTop (pos), 2.5f);
        // cap
        auto cap = juce::Rectangle<float> (cx - 9.0f, pos - 9.0f, 18.0f, 18.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (cap.translated (0.8f, 2.0f));
        juce::ColourGradient grad (juce::Colour (0xff9a9894), cap.getX(), cap.getY(), juce::Colour (0xff4d4c4a), cap.getRight(), cap.getBottom(), false);
        g.setGradientFill (grad);
        g.fillEllipse (cap);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (cap, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawLine (cap.getX() + 4, cap.getCentreY(), cap.getRight() - 4, cap.getCentreY(), 1.2f);
        return;
    }
    // horizontal (used for bipolar amounts in the mod matrix)
    const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
    auto slot = juce::Rectangle<float> (r.getX() + 2.0f, r.getCentreY() - 3.0f, r.getWidth() - 4.0f, 6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (slot, 3.0f);
    const float zero = bipolar ? slot.getCentreX() : slot.getX();
    g.setColour (pos >= zero ? accent : accent2);
    g.fillRoundedRectangle (juce::Rectangle<float> (std::min (zero, pos), slot.getY(), std::abs (pos - zero), slot.getHeight()), 3.0f);
    g.setColour (ivory);
    g.fillRoundedRectangle (juce::Rectangle<float> (pos - 2.0f, r.getCentreY() - 7.0f, 4.0f, 14.0f), 1.5f);
}

// ------------------------------------------------------------------ switches & buttons
void VoxLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    using namespace colours;
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const juce::String style = b.getProperties().getWithDefault ("style", "led");
    if (style == "switch")
    {
        // vertical metal toggle switch
        auto body = r.withSizeKeepingCentre (std::min (14.0f, r.getWidth()), std::min (30.0f, r.getHeight()));
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.fillRoundedRectangle (body, 7.0f);
        g.setColour (line);
        g.drawRoundedRectangle (body, 7.0f, 1.0f);
        auto lever = juce::Rectangle<float> (body.getX() + 2.0f, on ? body.getY() + 2.0f : body.getBottom() - 14.0f, body.getWidth() - 4.0f, 12.0f);
        juce::ColourGradient grad (juce::Colour (0xffc9c7c2), lever.getX(), lever.getY(), juce::Colour (0xff6b6a67), lever.getRight(), lever.getBottom(), false);
        g.setGradientFill (grad);
        g.fillEllipse (lever);
        if (on) { g.setColour (accent.withAlpha (0.8f)); g.fillEllipse (body.getCentreX() - 2.0f, body.getBottom() + 3.0f, 4.0f, 4.0f); }
        return;
    }
    // LED push button with label
    auto led = r.removeFromLeft (std::min (r.getHeight(), 14.0f)).withSizeKeepingCentre (9.0f, 9.0f);
    if (on)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.fillEllipse (led.expanded (3.0f));
    }
    g.setColour (on ? accent : juce::Colour (0xff3d2a28));
    g.fillEllipse (led);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (led, 1.0f);
    g.setColour (highlighted ? text : textDim);
    g.setFont (Fonts::bold (11.0f));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (5.0f), juce::Justification::centredLeft, true);
}

void VoxLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    using namespace colours;
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const bool flat = b.getProperties().getWithDefault ("flat", false);
    if (flat)
    {
        if (on) { g.setColour (accent); g.fillRect (r.removeFromBottom (2.0f)); }
        else if (highlighted) { g.setColour (line); g.fillRect (r.removeFromBottom (2.0f)); }
        return;
    }
    g.setColour (on ? accent.withAlpha (0.9f) : (down ? panelDeep : (highlighted ? panelLight.brighter (0.1f) : panelLight)));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? accent.brighter (0.3f) : line);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void VoxLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool highlighted, bool)
{
    using namespace colours;
    const bool flat = b.getProperties().getWithDefault ("flat", false);
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? juce::Colours::white : (highlighted ? text : (flat ? textDim : text)));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, true);
}

juce::Font VoxLookAndFeel::getTextButtonFont (juce::TextButton& b, int h)
{
    const bool flat = b.getProperties().getWithDefault ("flat", false);
    return flat ? Fonts::bold (std::min (13.0f, (float) h * 0.5f)) : Fonts::bold (std::min (12.5f, (float) h * 0.5f));
}

// ------------------------------------------------------------------ combo / popup / labels
void VoxLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace colours;
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (panelDeep);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.hasKeyboardFocus (false) ? accent : line);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 3.5f, ay - 1.8f, ax + 3.5f, ay - 1.8f, ax, ay + 2.5f);
    g.setColour (textDim);
    g.fillPath (arrow);
}

juce::Font VoxLookAndFeel::getComboBoxFont (juce::ComboBox& b) { return Fonts::regular (std::min (12.0f, (float) b.getHeight() * 0.55f)); }

void VoxLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 0, box.getWidth() - 18, box.getHeight());
    label.setFont (getComboBoxFont (box));
}

juce::Font VoxLookAndFeel::getPopupMenuFont() { return Fonts::regular (13.0f); }

void VoxLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (colours::panelDeep);
    g.setColour (colours::line);
    g.drawRect (0, 0, w, h, 1);
}

juce::Font VoxLookAndFeel::getLabelFont (juce::Label& l) { return l.getFont(); }

void VoxLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.fillAll (colours::panelDeep);
    g.setColour (colours::accent.withAlpha (0.7f));
    g.drawRect (0, 0, w, h, 1);
    g.setColour (colours::text);
    g.setFont (Fonts::regular (12.0f));
    g.drawFittedText (text, 6, 2, w - 12, h - 4, juce::Justification::centredLeft, 3);
}

void VoxLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (colours::panelDeep);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 3.0f);
}

void VoxLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& e)
{
    g.setColour (e.hasKeyboardFocus (true) ? colours::accent : colours::line);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 3.0f, 1.0f);
}

void VoxLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                                    int thumbSize, bool over, bool)
{
    auto t = vertical ? juce::Rectangle<float> ((float) x + 2, (float) thumbStart, (float) w - 4, (float) thumbSize)
                      : juce::Rectangle<float> ((float) thumbStart, (float) y + 2, (float) thumbSize, (float) h - 4);
    g.setColour (over ? colours::textDim : colours::line);
    g.fillRoundedRectangle (t, 3.0f);
}

// ------------------------------------------------------------------ hardware ornaments
void VoxLookAndFeel::drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
{
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - r + 0.7f, c.y - r + 1.4f, 2 * r, 2 * r);
    juce::ColourGradient grad (juce::Colour (0xff8d8b87), c.x - r, c.y - r, juce::Colour (0xff3e3d3b), c.x + r, c.y + r, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    juce::Path slot;
    slot.addRectangle (-r * 0.65f, -0.8f, r * 1.3f, 1.6f);
    slot.applyTransform (juce::AffineTransform::rotation (0.7f).translated (c));
    g.fillPath (slot);
}

void VoxLookAndFeel::drawWood (juce::Graphics& g, juce::Rectangle<float> r, int seed)
{
    juce::ColourGradient base (colours::woodLight, r.getX(), r.getY(), colours::woodDark, r.getRight(), r.getBottom(), false);
    g.setGradientFill (base);
    g.fillRect (r);
    juce::Random rng (seed);
    // grain: long, slightly wavy vertical strokes
    for (int k = 0; k < 46; ++k)
    {
        const float x0 = r.getX() + rng.nextFloat() * r.getWidth();
        const float amp = 0.6f + rng.nextFloat() * 2.2f, freq = 0.004f + rng.nextFloat() * 0.01f, ph = rng.nextFloat() * 6.28f;
        juce::Path p;
        p.startNewSubPath (x0, r.getY());
        for (float yy = r.getY(); yy <= r.getBottom(); yy += 6.0f) p.lineTo (x0 + amp * std::sin (yy * freq * 6.28f + ph), yy);
        g.setColour ((rng.nextBool() ? juce::Colours::black : juce::Colour (0xffb07a4f)).withAlpha (0.05f + rng.nextFloat() * 0.12f));
        g.strokePath (p, juce::PathStrokeType (0.6f + rng.nextFloat() * 1.4f));
    }
    // edge shading
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.35f), r.getX(), r.getCentreY(), juce::Colours::transparentBlack, r.getX() + r.getWidth() * 0.4f, r.getCentreY(), false);
    g.setGradientFill (shade);
    g.fillRect (r);
    juce::ColourGradient shade2 (juce::Colours::black.withAlpha (0.45f), r.getRight(), r.getCentreY(), juce::Colours::transparentBlack, r.getRight() - r.getWidth() * 0.4f, r.getCentreY(), false);
    g.setGradientFill (shade2);
    g.fillRect (r);
}

void VoxLookAndFeel::drawPanelBackground (juce::Graphics& g, juce::Rectangle<float> r)
{
    juce::ColourGradient grad (juce::Colour (0xff242427), r.getX(), r.getY(), juce::Colour (0xff1a1a1c), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRect (r);
    // fine brushed texture
    juce::Random rng (11);
    for (int k = 0; k < 220; ++k)
    {
        const float yy = r.getY() + rng.nextFloat() * r.getHeight();
        g.setColour (juce::Colours::white.withAlpha (0.008f + rng.nextFloat() * 0.012f));
        g.drawHorizontalLine ((int) yy, r.getX(), r.getRight());
    }
}

void VoxLookAndFeel::drawSectionLabel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Justification j)
{
    g.setColour (colours::text.withAlpha (0.85f));
    g.setFont (Fonts::regular (13.0f).withExtraKerningFactor (0.12f));
    g.drawText (t, r, j, false);
}
} // namespace vox::ui
