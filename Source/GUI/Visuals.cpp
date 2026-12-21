#include "Visuals.h"

namespace vox::ui
{
void setParamValue (Ctx& ctx, int param, float value, bool gesture)
{
    auto* p = ctx.proc.params[(size_t) param];
    if (gesture) p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (value));
    if (gesture) p->endChangeGesture();
}

float getParamValue (Ctx& ctx, int param)
{
    auto* p = ctx.proc.params[(size_t) param];
    return p->convertFrom0to1 (p->getValue());
}

// ============================================================================ VowelOrb
VowelOrb::VowelOrb (Ctx& c) : ctx (c)
{
    setTooltip ("Drag: vowel morph (X: A-E-I-O-U, Y: bass to soprano)  - Engine 3");
}

juce::Rectangle<float> VowelOrb::padArea() const
{
    auto r = getLocalBounds().toFloat();
    const float s = std::min (r.getWidth(), r.getHeight()) * 0.62f;
    return r.withSizeKeepingCentre (s * 1.25f, s * 0.62f).translated (0, r.getHeight() * 0.16f);
}

void VowelOrb::tick()
{
    auto& s = ctx.proc.synth;
    const int w = s.scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < 512; ++i) scopeBuf[i] = s.scope[(w - 512 + i) & (Synth::kScopeSize - 1)];
    phase += 0.01f;
    repaint();
}

void VowelOrb::paint (juce::Graphics& g)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat();
    const auto c = juce::Point<float> (r.getCentreX(), r.getCentreY() - r.getHeight() * 0.1f);

    // radiating string lines (original motif: a "vocal cord" fan), bending with the output signal
    const int numLines = 9;
    for (int k = 0; k < numLines; ++k)
    {
        const float t = (float) k / (float) (numLines - 1) - 0.5f;
        juce::Path top, bot;
        top.startNewSubPath (c.x + t * r.getWidth() * 0.32f, r.getY() + 4);
        bot.startNewSubPath (c.x + t * r.getWidth() * 0.32f, r.getBottom() - 4);
        const int seg = 24;
        for (int s = 1; s <= seg; ++s)
        {
            const float u = (float) s / (float) seg;
            const float amp = scopeBuf[(k * 37 + s * 19) & 511] * 10.0f * u;
            top.lineTo (c.x + t * r.getWidth() * 0.32f * (1.0f - u) + amp, r.getY() + 4 + (c.y - 34 - r.getY()) * u);
            bot.lineTo (c.x + t * r.getWidth() * 0.32f * (1.0f - u) - amp, r.getBottom() - 4 - (r.getBottom() - c.y - 34) * u);
        }
        g.setColour (text.withAlpha (0.16f + 0.1f * (1.0f - std::abs (t) * 2.0f)));
        g.strokePath (top, juce::PathStrokeType (1.0f));
        g.strokePath (bot, juce::PathStrokeType (1.0f));
    }

    // logo
    g.setFont (Fonts::display (std::min (60.0f, r.getHeight() * 0.19f)).withExtraKerningFactor (0.22f));
    auto logoArea = juce::Rectangle<float> (r.getX(), c.y - 36, r.getWidth(), 72);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText ("VOXERA", logoArea.translated (1.5f, 2.5f), juce::Justification::centred);
    juce::ColourGradient lg (accent.brighter (0.15f), logoArea.getX(), logoArea.getY(), accent.darker (0.35f), logoArea.getX(), logoArea.getBottom(), false);
    g.setGradientFill (lg);
    g.drawText ("VOXERA", logoArea, juce::Justification::centred);

    // vowel pad
    auto pad = padArea();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (pad, 8.0f);
    g.setColour (line);
    g.drawRoundedRectangle (pad, 8.0f, 1.0f);
    const char* vowels[5] = { "A", "E", "I", "O", "U" };
    g.setFont (Fonts::bold (10.0f));
    for (int k = 0; k < 5; ++k)
    {
        const float x = pad.getX() + 10 + (pad.getWidth() - 20) * (float) k / 4.0f;
        g.setColour (textDim.withAlpha (0.5f));
        g.drawVerticalLine ((int) x, pad.getY() + 14, pad.getBottom() - 4);
        g.setColour (textDim);
        g.drawText (vowels[k], juce::Rectangle<float> (x - 8, pad.getY() + 1, 16, 12), juce::Justification::centred);
    }
    const float vx = getParamValue (ctx, FmX), vy = getParamValue (ctx, FmY);
    const bool e3on = getParamValue (ctx, E3_On) > 0.5f;
    const auto dot = juce::Point<float> (pad.getX() + 10 + (pad.getWidth() - 20) * vx, pad.getBottom() - 6 - (pad.getHeight() - 22) * vy);
    const float pulse = 1.0f + 0.15f * std::sin (phase * 6.0f);
    g.setColour ((e3on ? accent : textDim).withAlpha (0.25f));
    g.fillEllipse (dot.x - 10 * pulse, dot.y - 10 * pulse, 20 * pulse, 20 * pulse);
    g.setColour (e3on ? accent : textDim);
    g.fillEllipse (dot.x - 5, dot.y - 5, 10, 10);
    g.setColour (textDim);
    g.setFont (Fonts::bold (9.0f));
    g.drawText (e3on ? "VOWEL MORPH" : "VOWEL MORPH (ENGINE 3 OFF)", pad.withTop (pad.getBottom()).withHeight (14), juce::Justification::centred);
}

void VowelOrb::setFromMouse (juce::Point<float> p)
{
    auto pad = padArea();
    const float x = juce::jlimit (0.0f, 1.0f, (p.x - pad.getX() - 10) / (pad.getWidth() - 20));
    const float y = juce::jlimit (0.0f, 1.0f, (pad.getBottom() - 6 - p.y) / (pad.getHeight() - 22));
    setParamValue (ctx, FmX, x, false);
    setParamValue (ctx, FmY, y, false);
}

void VowelOrb::mouseDown (const juce::MouseEvent& e)
{
    if (! padArea().expanded (8).contains (e.position)) return;
    dragging = true;
    ctx.proc.params[FmX]->beginChangeGesture();
    ctx.proc.params[FmY]->beginChangeGesture();
    setFromMouse (e.position);
}
void VowelOrb::mouseDrag (const juce::MouseEvent& e) { if (dragging) setFromMouse (e.position); }
void VowelOrb::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    ctx.proc.params[FmX]->endChangeGesture();
    ctx.proc.params[FmY]->endChangeGesture();
}

// ============================================================================ meters / LED
void StereoMeter::tick()
{
    auto& s = ctx.proc.synth;
    l = std::max (s.peakL.load(), l * 0.85f);
    r = std::max (s.peakR.load(), r * 0.85f);
    holdL = std::max (l, holdL - 0.01f); holdR = std::max (r, holdR - 0.01f);
    repaint();
}

void StereoMeter::paint (juce::Graphics& g)
{
    auto a = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (a, 3.0f);
    auto bar = [&] (juce::Rectangle<float> b, float v, float hold)
    {
        const float db = juce::jlimit (-60.0f, 3.0f, juce::Decibels::gainToDecibels (v, -60.0f));
        const float frac = (db + 60.0f) / 63.0f;
        juce::ColourGradient cg (colours::accent2.withAlpha (0.8f), b.getX(), 0, colours::accent, b.getRight(), 0, false);
        cg.addColour (0.85, juce::Colour (0xffe8c25a));
        g.setGradientFill (cg);
        g.fillRect (b.withWidth (b.getWidth() * frac));
        const float hf = (juce::jlimit (-60.0f, 3.0f, juce::Decibels::gainToDecibels (hold, -60.0f)) + 60.0f) / 63.0f;
        g.setColour (colours::text);
        g.fillRect (b.getX() + b.getWidth() * hf - 1.0f, b.getY(), 1.5f, b.getHeight());
    };
    auto in = a.reduced (3.0f);
    bar (in.removeFromTop (in.getHeight() * 0.5f).reduced (0, 1), l, holdL);
    bar (in.reduced (0, 1), r, holdR);
}

void MidiLed::tick()
{
    const auto c = ctx.proc.synth.midiEventCounter.load();
    if (c != last) { last = c; glow = 1.0f; }
    else glow *= 0.85f;
    repaint();
}

void MidiLed::paint (juce::Graphics& g)
{
    auto a = getLocalBounds().toFloat();
    auto led = a.removeFromLeft (a.getHeight()).withSizeKeepingCentre (8, 8);
    g.setColour (colours::accent.withAlpha (0.2f + 0.8f * glow));
    g.fillEllipse (led);
    if (glow > 0.05f) { g.setColour (colours::accent.withAlpha (0.3f * glow)); g.fillEllipse (led.expanded (4)); }
    g.setColour (colours::textDim);
    g.setFont (Fonts::bold (10.0f));
    g.drawText ("MIDI  " + juce::String (ctx.proc.synth.activeVoiceCount.load()) + "v", a.withTrimmedLeft (4), juce::Justification::centredLeft);
}

// ============================================================================ StepBars
StepBars::StepBars (Ctx& c, juce::Array<int> p, bool bi, juce::Colour col, juce::String cap)
    : ctx (c), params (std::move (p)), bipolar (bi), colour (col), caption (std::move (cap)) { length = params.size(); }

void StepBars::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r, 4.0f);
    if (caption.isNotEmpty())
    {
        g.setColour (colours::textDim);
        g.setFont (Fonts::bold (9.5f));
        g.drawText (caption, r.removeFromTop (13).reduced (4, 0), juce::Justification::centredLeft);
    }
    r = r.reduced (3.0f);
    const int n = params.size();
    const float w = r.getWidth() / (float) n;
    const float zeroY = bipolar ? r.getCentreY() : r.getBottom();
    for (int i = 0; i < n; ++i)
    {
        auto cell = juce::Rectangle<float> (r.getX() + w * (float) i, r.getY(), w, r.getHeight()).reduced (1.5f, 0);
        const bool inRange = i < length;
        g.setColour (i == active ? colours::panelLight.brighter (0.2f) : colours::panelLight.withAlpha (inRange ? 0.6f : 0.2f));
        g.fillRect (cell);
        const ParamDef& d = paramDef (params[i]);
        const float v = getParamValue (ctx, params[i]);
        const float norm = (v - d.minV) / (d.maxV - d.minV);
        const float y = cell.getBottom() - norm * cell.getHeight();
        auto bar = juce::Rectangle<float>::leftTopRightBottom (cell.getX(), std::min (y, zeroY), cell.getRight(), std::max (y, zeroY));
        g.setColour (colour.withAlpha (inRange ? (i == active ? 1.0f : 0.75f) : 0.25f));
        g.fillRect (bar);
        if (i % 4 == 0) { g.setColour (colours::line); g.drawVerticalLine ((int) cell.getX() - 1, r.getY(), r.getBottom()); }
    }
    if (bipolar) { g.setColour (colours::line); g.drawHorizontalLine ((int) zeroY, r.getX(), r.getRight()); }
}

void StepBars::apply (juce::Point<float> p)
{
    auto r = getLocalBounds().toFloat();
    if (caption.isNotEmpty()) r.removeFromTop (13);
    r = r.reduced (3.0f);
    const int n = params.size();
    const int i = juce::jlimit (0, n - 1, (int) ((p.x - r.getX()) / (r.getWidth() / (float) n)));
    const float norm = juce::jlimit (0.0f, 1.0f, (r.getBottom() - p.y) / r.getHeight());
    const ParamDef& d = paramDef (params[i]);
    if (! gestureOpen.contains (params[i])) { ctx.proc.params[(size_t) params[i]]->beginChangeGesture(); gestureOpen.add (params[i]); }
    float v = d.minV + norm * (d.maxV - d.minV);
    if (bipolar) v = std::round (v * 16.0f) / 16.0f;
    setParamValue (ctx, params[i], v, false);
    lastIndex = i;
    repaint();
}

void StepBars::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        const int i = juce::jlimit (0, params.size() - 1, (int) ((e.position.x - r.getX()) / (r.getWidth() / (float) params.size())));
        showParamMenu (ctx, params[i], this);
        return;
    }
    apply (e.position);
}
void StepBars::mouseDrag (const juce::MouseEvent& e) { if (! e.mods.isPopupMenu()) apply (e.position); }
void StepBars::mouseUp (const juce::MouseEvent&)
{
    for (int p : gestureOpen) ctx.proc.params[(size_t) p]->endChangeGesture();
    gestureOpen.clear();
}

// ============================================================================ RatchetRow
void RatchetRow::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f, 0);
    const float w = r.getWidth() / (float) kNumSeqSteps;
    g.setFont (Fonts::bold (10.0f));
    for (int i = 0; i < kNumSeqSteps; ++i)
    {
        auto cell = juce::Rectangle<float> (r.getX() + w * (float) i, r.getY(), w, r.getHeight()).reduced (1.5f, 1.0f);
        const int v = (int) std::lround (getParamValue (ctx, seqParam (i, Seq_R1)));
        g.setColour (v > 1 ? colours::accent2.withAlpha (0.35f) : colours::panelLight.withAlpha (0.5f));
        g.fillRoundedRectangle (cell, 2.0f);
        g.setColour (v > 1 ? colours::text : colours::textDim);
        g.drawText ("x" + juce::String (v), cell, juce::Justification::centred);
    }
}

void RatchetRow::mouseDown (const juce::MouseEvent& e)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f, 0);
    const int i = juce::jlimit (0, kNumSeqSteps - 1, (int) ((e.position.x - r.getX()) / (r.getWidth() / (float) kNumSeqSteps)));
    const int id = seqParam (i, Seq_R1);
    if (e.mods.isPopupMenu()) { showParamMenu (ctx, id, this); return; }
    const int v = (int) std::lround (getParamValue (ctx, id));
    setParamValue (ctx, id, (float) (v % 4 + 1));
    repaint();
}

// ============================================================================ WaveformView
void WaveformView::tick()
{
    auto t = ctx.proc.samples->getThumbnail (slot);
    auto n = ctx.proc.samples->getSetName (slot);
    auto st = ctx.proc.samples->getStatus();
    if (t != thumb || n != name || st != status) { thumb = std::move (t); name = n; status = st; }
    repaint();
}

void WaveformView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r, 5.0f);
    auto plot = r.reduced (6, 16);
    const float s0 = getParamValue (ctx, SmpStart), s1 = getParamValue (ctx, SmpEnd);
    const float l0 = getParamValue (ctx, SmpLoopS), l1 = getParamValue (ctx, SmpLoopE);
    const bool loop = getParamValue (ctx, SmpLoop) > 0.5f;
    const bool rev = getParamValue (ctx, SmpReverse) > 0.5f;
    if (loop)
    {
        g.setColour (colours::accent2.withAlpha (0.12f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (plot.getX() + plot.getWidth() * l0, plot.getY(), plot.getX() + plot.getWidth() * l1, plot.getBottom()));
    }
    if (! thumb.empty())
    {
        juce::Path p;
        const int n = (int) thumb.size();
        for (int i = 0; i < n; ++i)
        {
            const float v = thumb[(size_t) (rev ? n - 1 - i : i)];
            const float x = plot.getX() + plot.getWidth() * (float) i / (float) (n - 1);
            p.addRectangle (x, plot.getCentreY() - v * plot.getHeight() * 0.5f, std::max (1.0f, plot.getWidth() / (float) n), std::max (1.0f, v * plot.getHeight()));
        }
        g.setColour (colours::text.withAlpha (0.75f));
        g.fillPath (p);
    }
    auto marker = [&] (float f, juce::Colour c) { g.setColour (c); g.drawVerticalLine ((int) (plot.getX() + plot.getWidth() * f), plot.getY(), plot.getBottom()); };
    marker (s0, colours::accent); marker (s1, colours::accent.withAlpha (0.6f));
    if (loop) { marker (l0, colours::accent2); marker (l1, colours::accent2); }
    const int mode = (int) std::lround (getParamValue (ctx, SmpMode));
    if (mode > 0) marker (getParamValue (ctx, GrainPos), juce::Colours::white.withAlpha (0.8f));
    g.setColour (colours::textDim);
    g.setFont (Fonts::bold (10.0f));
    g.drawText ((slot == 0 ? "A: " : "B: ") + name, r.reduced (8, 2).removeFromTop (13), juce::Justification::centredLeft);
    if (status.isNotEmpty()) { g.setColour (colours::accent); g.drawText (status, r.reduced (8, 2).removeFromBottom (13), juce::Justification::centredRight); }
}

// ============================================================================ ModGraph
void ModGraph::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r, 5.0f);
    struct Route { int src, dst; float amt; bool on; };
    juce::Array<Route> routes;
    juce::Array<int> srcs, dsts;
    for (int k = 0; k < kNumModSlots; ++k)
    {
        const int s = (int) std::lround (getParamValue (ctx, modParam (k, Mod1_Src)));
        const int d = (int) std::lround (getParamValue (ctx, modParam (k, Mod1_Dst)));
        if (s == 0 || d == 0) continue;
        routes.add ({ s, d, getParamValue (ctx, modParam (k, Mod1_Amt)), getParamValue (ctx, modParam (k, Mod1_On)) > 0.5f });
        srcs.addIfNotAlreadyThere (s); dsts.addIfNotAlreadyThere (d);
    }
    g.setFont (Fonts::bold (10.0f));
    if (routes.isEmpty())
    {
        g.setColour (colours::textDim);
        g.drawText ("No modulation routings - pick a source and destination in the matrix", r, juce::Justification::centred);
        return;
    }
    std::sort (srcs.begin(), srcs.end()); std::sort (dsts.begin(), dsts.end());
    auto inner = r.reduced (10, 12);
    const float leftX = inner.getX() + 110, rightX = inner.getRight() - 110;
    auto ys = [&] (int i, int n) { return inner.getY() + inner.getHeight() * ((float) i + 0.5f) / (float) n; };
    for (auto& rt : routes)
    {
        const float y0 = ys (srcs.indexOf (rt.src), srcs.size()), y1 = ys (dsts.indexOf (rt.dst), dsts.size());
        juce::Path p;
        p.startNewSubPath (leftX, y0);
        p.cubicTo (leftX + (rightX - leftX) * 0.45f, y0, leftX + (rightX - leftX) * 0.55f, y1, rightX, y1);
        g.setColour ((rt.amt >= 0 ? colours::accent : colours::accent2).withAlpha (rt.on ? 0.35f + 0.6f * std::abs (rt.amt) : 0.12f));
        g.strokePath (p, juce::PathStrokeType (1.0f + 3.0f * std::abs (rt.amt)));
    }
    for (int i = 0; i < srcs.size(); ++i)
    {
        const float y = ys (i, srcs.size());
        g.setColour (colours::accent2); g.fillEllipse (leftX - 4, y - 4, 8, 8);
        g.setColour (colours::text); g.drawText (choices::modSources[srcs[i]], juce::Rectangle<float> (inner.getX(), y - 8, 102, 16), juce::Justification::centredRight);
    }
    for (int i = 0; i < dsts.size(); ++i)
    {
        const float y = ys (i, dsts.size());
        g.setColour (colours::accent); g.fillEllipse (rightX - 4, y - 4, 8, 8);
        g.setColour (colours::text); g.drawText (choices::modDests[dsts[i]], juce::Rectangle<float> (rightX + 8, y - 8, 102, 16), juce::Justification::centredLeft);
    }
}

// ============================================================================ LfoScope
void LfoScope::tick()
{
    hist[w] = ctx.proc.synth.lfoView[idx].load();
    w = (w + 1) % 96;
    repaint();
}

void LfoScope::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (r, 3.0f);
    juce::Path p;
    for (int i = 0; i < 96; ++i)
    {
        const float v = hist[(w + i) % 96];
        const float x = r.getX() + r.getWidth() * (float) i / 95.0f, y = r.getCentreY() - v * r.getHeight() * 0.42f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (colours::accent2);
    g.strokePath (p, juce::PathStrokeType (1.5f));
}
} // namespace vox::ui
