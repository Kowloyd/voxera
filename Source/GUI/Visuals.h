// VOXERA – animated displays: vowel orb (XY), meters, step editors, waveform and modulation graph
#pragma once
#include "Controls.h"

namespace vox::ui
{
/** Helper: set a parameter from the GUI in real units, with a host gesture. */
void setParamValue (Ctx& ctx, int param, float value, bool gesture = true);
float getParamValue (Ctx& ctx, int param);

/** Central hero display: drag the orb to morph vowels (Formant X/Y), output waveform drawn as a ring. */
class VowelOrb : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit VowelOrb (Ctx& c);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();

private:
    juce::Rectangle<float> padArea() const;
    void setFromMouse (juce::Point<float> p);
    Ctx& ctx;
    float scopeBuf[512] {};
    float phase = 0.0f;
    bool dragging = false;
};

class StereoMeter : public juce::Component
{
public:
    explicit StereoMeter (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void tick();
private:
    Ctx& ctx;
    float l = 0, r = 0, holdL = 0, holdR = 0;
};

class MidiLed : public juce::Component
{
public:
    explicit MidiLed (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void tick();
private:
    Ctx& ctx;
    uint32_t last = 0;
    float glow = 0;
};

/** Bar editor bound to a list of parameters (sequencer values / probabilities / LFO custom steps). */
class StepBars : public juce::Component
{
public:
    StepBars (Ctx& c, juce::Array<int> params, bool bipolar, juce::Colour colour, juce::String caption);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void setActiveStep (int s) { if (s != active) { active = s; repaint(); } }
    void setLength (int n) { if (n != length) { length = n; repaint(); } }

private:
    void apply (juce::Point<float> p);
    Ctx& ctx;
    juce::Array<int> params;
    bool bipolar;
    juce::Colour colour;
    juce::String caption;
    int active = -1, length = 16, lastIndex = -1;
    juce::Array<int> gestureOpen;
};

/** Ratchet row: click cycles 1..4. */
class RatchetRow : public juce::Component
{
public:
    explicit RatchetRow (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    Ctx& ctx;
};

/** Waveform of the selected sample set (engine 2) with start/end/loop markers. */
class WaveformView : public juce::Component
{
public:
    WaveformView (Ctx& c, int slotIndex) : ctx (c), slot (slotIndex) {}
    void paint (juce::Graphics&) override;
    void tick();
private:
    Ctx& ctx;
    int slot;
    std::vector<float> thumb;
    juce::String name, status;
};

/** Visual modulation routing: sources (rows) × destinations used (columns) with amount-coloured nodes. */
class ModGraph : public juce::Component
{
public:
    explicit ModGraph (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
private:
    Ctx& ctx;
};

/** Small live LFO trace. */
class LfoScope : public juce::Component
{
public:
    LfoScope (Ctx& c, int index) : ctx (c), idx (index) {}
    void paint (juce::Graphics&) override;
    void tick();
private:
    Ctx& ctx;
    int idx;
    float hist[96] {};
    int w = 0;
};
} // namespace vox::ui
