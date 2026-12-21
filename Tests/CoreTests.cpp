// VOXERA – automated tests for the JUCE-independent DSP core.
// Build: part of CMake (target VoxeraCoreTests, run with ctest) or standalone with any C++17 compiler.
#include "Synth/Synth.h"
#include "Engines/VocalSampleEngine/VocalRenderer.h"
#include "Presets/FactoryPresets.h"
#include "Presets/PresetFormat.h"
#include <cstdio>
#include <vector>
#include <map>
#include <set>
#include <functional>
#include <complex>
#include <chrono>

using namespace vox;

static int gFailures = 0, gChecks = 0;
#define CHECK(cond, ...) do { ++gChecks; if (! (cond)) { ++gFailures; std::printf ("  FAIL %s:%d  %s  ", __FILE__, __LINE__, #cond); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static std::map<std::string, std::function<void()>>& registry() { static std::map<std::string, std::function<void()>> r; return r; }
struct Reg { Reg (const char* n, std::function<void()> f) { registry()[n] = std::move (f); } };
#define TEST(name) static void name(); static Reg reg_##name (#name, name); static void name()

// ------------------------------------------------------------------ helpers
static const double SR = 48000.0;

static float estimateFreq (const std::vector<float>& x, int start, int len)
{
    // zero crossings with linear interpolation
    double first = -1, last = -1; int count = 0;
    for (int i = start + 1; i < start + len; ++i)
        if (x[(size_t) i - 1] <= 0.0f && x[(size_t) i] > 0.0f)
        {
            const double t = (double) (i - 1) + (double) (-x[(size_t) i - 1] / (x[(size_t) i] - x[(size_t) i - 1]));
            if (first < 0) { first = t; }
            last = t; ++count;
        }
    if (count < 2) return 0.0f;
    return (float) (SR * (count - 1) / (last - first));
}

static double bandEnergy (const std::vector<float>& x, int start, int len, double f0, double f1)
{
    // Goertzel scan
    double e = 0;
    for (double f = f0; f <= f1; f += 10.0)
    {
        const double w = 2.0 * 3.14159265358979 * f / SR, c = 2.0 * std::cos (w);
        double s1 = 0, s2 = 0;
        for (int i = 0; i < len; ++i) { const double s0 = x[(size_t) (start + i)] + c * s1 - s2; s2 = s1; s1 = s0; }
        e += s1 * s1 + s2 * s2 - c * s1 * s2;
    }
    return e;
}

struct Rig
{
    Synth s;
    std::vector<float> L, R;
    Transport tr;
    Rig()
    {
        s.prepare (SR, 512);
        for (int e = 0; e < 3; ++e) s.setParam (engineParam (e, E1_On), 0);
        for (int id : { RvbOn, DlyOn, WidOn }) s.setParam (id, 0);
    }
    void run (int samples, std::vector<MidiEvent> evs = {})
    {
        const size_t base = L.size();
        L.resize (base + (size_t) samples); R.resize (base + (size_t) samples);
        for (int off = 0; off < samples; off += 256)
        {
            const int n = std::min (256, samples - off);
            std::vector<MidiEvent> blockEv;
            for (auto e : evs) if (e.sampleOffset >= off && e.sampleOffset < off + n) { e.sampleOffset -= off; blockEv.push_back (e); }
            s.process (&L[base + (size_t) off], &R[base + (size_t) off], n, blockEv.data(), (int) blockEv.size(), tr);
            if (tr.hasPpq) tr.ppqAtBlockStart += n / SR * tr.bpm / 60.0;
        }
    }
    static MidiEvent on (int note, float vel = 0.8f, int at = 0, int ch = 1) { return { MidiEvent::NoteOn, (uint8_t) ch, (uint8_t) note, 0, vel, at }; }
    static MidiEvent off (int note, int at = 0, int ch = 1) { return { MidiEvent::NoteOff, (uint8_t) ch, (uint8_t) note, 0, 0.0f, at }; }
    static MidiEvent cc (int num, float v, int at = 0, int ch = 1) { return { MidiEvent::Controller, (uint8_t) ch, (uint8_t) num, 0, v, at }; }
    void sineEngine1()
    {
        s.setParam (E1_On, 1); s.setParam (Osc1Wave, 0); s.setParam (Osc2Level, 0); s.setParam (Drift, 0);
        s.setParam (E1_FType, 0); s.setParam (E1_Cutoff, 20000); s.setParam (E1_EnvAmt, 0); s.setParam (E1_KeyTrk, 0);
        s.setParam (E1_Route, 1); s.setParam (Spread, 0);
    }
    bool finite() const { for (size_t i = 0; i < L.size(); ++i) if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) return false; return true; }
    float peak() const { float p = 0; for (size_t i = 0; i < L.size(); ++i) p = std::max (p, std::max (std::fabs (L[i]), std::fabs (R[i]))); return p; }
    double rms (size_t a, size_t b) const { double e = 0; for (size_t i = a; i < b; ++i) e += (double) L[i] * L[i]; return std::sqrt (e / (double) std::max<size_t> (1, b - a)); }
};

// ------------------------------------------------------------------ oscillators
TEST (oscillator_accuracy)
{
    for (Wave w : { Wave::Sine, Wave::Triangle, Wave::Saw, Wave::Square, Wave::Pulse, Wave::Variable })
    {
        BLOscillator o; o.setFrequency (220.0f, (float) SR);
        std::vector<float> x (48000);
        for (auto& v : x) v = o.tick (w, 0.3f, 0.5f);
        const float f = estimateFreq (x, 1000, 40000);
        CHECK (std::fabs (f - 220.0f) < 0.5f, "wave %d freq %.3f", (int) w, f);
        float pk = 0; for (auto v : x) pk = std::max (pk, std::fabs (v));
        CHECK (pk < 1.25f && pk > 0.7f, "wave %d peak %.3f", (int) w, pk);
    }
}

TEST (oscillator_antialiasing)
{
    // saw at 3.1 kHz: compare energy at a strong alias frequency (fs - 7*f0... folded) vs fundamental
    const float f0 = 3100.0f;
    BLOscillator o; o.setFrequency (f0, (float) SR);
    std::vector<float> bl (16384), naive (16384);
    double ph = 0;
    for (size_t i = 0; i < bl.size(); ++i) { bl[i] = o.tick (Wave::Saw, 0.5f, 0.5f); naive[i] = (float) (2.0 * ph - 1.0); ph += f0 / SR; if (ph >= 1) ph -= 1; }
    // 8th harmonic 24.8 kHz folds to 23.2 kHz; 9th (27.9k) folds to 20.1 kHz
    const double alias = 48000.0 - 9 * f0;
    const double eb = bandEnergy (bl, 0, 8192, alias - 20, alias + 20), en = bandEnergy (naive, 0, 8192, alias - 20, alias + 20);
    CHECK (eb < en * 0.25, "PolyBLEP alias energy %.3g vs naive %.3g", eb, en);
}

// ------------------------------------------------------------------ filters
TEST (filter_stability_and_response)
{
    Rng rng (7);
    for (int t = 0; t <= 9; ++t)
    {
        MultiFilter f; f.prepare ((float) SR); f.setType ((FilterType) t);
        float mx = 0; bool ok = true;
        for (int blk = 0; blk < 400; ++blk)
        {
            f.update (20.0f + rng.uni() * 19000.0f, 1.0f, rng.uni(), rng.uni(), 50 + rng.uni() * 1000, (float) SR);
            for (int i = 0; i < 32; ++i)
            {
                const float y = f.process (rng.bi());
                if (! std::isfinite (y)) ok = false;
                mx = std::max (mx, std::fabs (y));
            }
        }
        CHECK (ok && mx < 60.0f, "filter type %d unstable (max %.2f)", t, mx);
    }
    // LP24 attenuation one octave above cutoff ≥ 18 dB (relative to passband)
    auto gainAt = [] (FilterType t, float hz)
    {
        MultiFilter f; f.prepare ((float) SR); f.setType (t); f.update (1000.0f, 0.0f, 0.0f, 0.0f, 440, (float) SR);
        double e = 0; for (int i = 0; i < 48000; ++i) { const float y = f.process (std::sin (2.0f * kPi * hz * (float) i / (float) SR)); if (i > 24000) e += (double) y * y; }
        return 10.0 * std::log10 (e / 12000.0);
    };
    const double pass = gainAt (FilterType::LP24, 200), stop = gainAt (FilterType::LP24, 2000);
    CHECK (pass - stop > 18.0, "LP24 attenuation %.1f dB", pass - stop);
    const double hpLow = gainAt (FilterType::HP, 200), hpHigh = gainAt (FilterType::HP, 5000);
    CHECK (hpHigh - hpLow > 18.0, "HP attenuation %.1f dB", hpHigh - hpLow);
}

// ------------------------------------------------------------------ envelopes
TEST (adsr_behaviour)
{
    ADSR e; e.setSampleRate ((float) SR); e.setParameters (0.1f, 0.2f, 0.5f, 0.3f); e.noteOn();
    int n = 0; while (e.getStage() == ADSR::Stage::Attack && n < 48000) { e.tick(); ++n; }
    CHECK (std::fabs (n / SR - 0.1) < 0.01, "attack time %.4f s", n / SR);
    for (int i = 0; i < 48000; ++i) e.tick();
    CHECK (std::fabs (e.getLevel() - 0.5f) < 0.01f, "sustain %.3f", e.getLevel());
    e.noteOff(); n = 0; while (e.isActive() && n < 96000) { e.tick(); ++n; }
    CHECK (! e.isActive() && std::fabs (n / SR - 0.3) < 0.05, "release time %.3f", n / SR);
    // kill must finish within ~4 ms
    e.noteOn(); for (int i = 0; i < 9600; ++i) e.tick(); e.kill(); n = 0; while (e.isActive()) { e.tick(); ++n; }
    CHECK (n < 220, "kill length %d samples", n);
}

// ------------------------------------------------------------------ formant synthesis
TEST (formant_synthesis)
{
    // vowel A (bass): energy around F1 (600 Hz) should exceed energy around 1.6 kHz trough, and I vowel has high F2
    auto render = [] (float x)
    {
        FormantVoice v; FormantSettings s; s.x = x; s.y = 0.0f; s.move = 0; s.vib = 0; s.breath = 0; s.noise = 0;
        FormantMods m; m.noteSt = 45; // 110 Hz
        v.start (1);
        std::vector<float> L (48000, 0.0f), R (48000, 0.0f);
        for (int off = 0; off < 48000; off += 32) v.render (&L[(size_t) off], &R[(size_t) off], 32, s, m, (float) SR);
        return L;
    };
    auto a = render (0.0f), i = render (0.5f);
    // A: strong F1 near 600 Hz. I: F1 drops (~250 Hz) and F2 rises (~1750 Hz) → spectral balance must move
    const double aF1 = bandEnergy (a, 12000, 16384, 550, 680), iF1 = bandEnergy (i, 12000, 16384, 550, 680);
    const double aLow = bandEnergy (a, 12000, 16384, 200, 340), iLow = bandEnergy (i, 12000, 16384, 200, 340);
    const double aF2 = bandEnergy (a, 12000, 16384, 1650, 1880), iF2 = bandEnergy (i, 12000, 16384, 1650, 1880);
    CHECK (aF1 > iF1 * 3.0, "A has more 600 Hz energy than I (%.3g vs %.3g)", aF1, iF1);
    CHECK (iLow / iF1 > aLow / aF1 * 3.0, "I has low F1 (ratio I %.3g, A %.3g)", iLow / iF1, aLow / aF1);
    CHECK (iF2 / iF1 > aF2 / aF1 * 2.0, "I has high F2 (I %.3g, A %.3g)", iF2 / iF1, aF2 / aF1);
    float pk = 0; for (auto v : a) pk = std::max (pk, std::fabs (v));
    CHECK (pk > 0.01f && pk < 4.0f, "formant level %.3f", pk);
}

// ------------------------------------------------------------------ samples
TEST (sample_playback_and_pitch)
{
    auto set = renderFactorySet (5 /* Male Ah */, 48000.0);
    CHECK (set && set->zones.size() == 16, "zones %zu", set ? set->zones.size() : 0);
    for (auto& z : set->zones)
    {
        const float hz = estimatePitchHz (z.left, z.sampleRate);
        const float expect = midiToHz ((float) z.rootKey);
        CHECK (std::fabs (12.0f * std::log2 (hz / expect)) < 0.35f, "zone root %d est %.2f exp %.2f", z.rootKey, hz, expect);
    }
    // engine playback: Male Ah at note 48 and 60 → octave apart
    for (int note : { 48, 60 })
    {
        Rig r; r.s.setParam (E2_On, 1); r.s.setParam (E2_Route, 1); r.s.setParam (Spread, 0);
        r.s.sampleSlot (0).publish (set, 0); r.s.sampleSlot (1).publish (set, 0);
        r.s.setParam (SmpRR, 0);
        r.run (48000, { Rig::on (note) });
        std::vector<float> mid (r.L.begin() + 12000, r.L.begin() + 36000);
        const float hz = estimatePitchHz (mid, SR);
        CHECK (std::fabs (12.0f * std::log2 (hz / midiToHz ((float) note))) < 0.4f, "sampler note %d -> %.2f Hz", note, hz);
        CHECK (r.finite(), "non-finite");
    }
}

TEST (sample_loop_is_click_free)
{
    auto set = renderFactorySet (2 /* Female Oo */, 48000.0);
    Rig r; r.s.setParam (E2_On, 1); r.s.setParam (E2_Route, 1); r.s.setParam (SmpLoop, 1);
    r.s.setParam (SmpLoopS, 0.3f); r.s.setParam (SmpLoopE, 0.5f); r.s.setParam (SmpXfade, 0.2f);
    r.s.sampleSlot (0).publish (set, 0); r.s.sampleSlot (1).publish (set, 0);
    r.run (48000 * 4, { Rig::on (67) });
    float maxStep = 0, avgStep = 0;
    for (size_t i = 24000; i < r.L.size(); ++i) { const float d = std::fabs (r.L[i] - r.L[i - 1]); maxStep = std::max (maxStep, d); avgStep += d; }
    avgStep /= (float) (r.L.size() - 24000);
    CHECK (maxStep < avgStep * 14.0f, "loop discontinuity max %.4f avg %.4f", maxStep, avgStep);
    CHECK (r.rms (96000, 190000) > 0.01, "loop keeps sounding (rms %.4f)", r.rms (96000, 190000));
}

TEST (sample_modes_granular_and_formant_lock)
{
    auto set = renderFactorySet (0, 48000.0);
    for (int mode : { 1, 2 })
    {
        Rig r; r.s.setParam (E2_On, 1); r.s.setParam (E2_Route, 1); r.s.setParam (SmpMode, (float) mode);
        r.s.sampleSlot (0).publish (set, 0); r.s.sampleSlot (1).publish (set, 0);
        r.run (48000, { Rig::on (64) });
        CHECK (r.finite() && r.rms (12000, 48000) > 0.005, "mode %d rms %.4f", mode, r.rms (12000, 48000));
        if (mode == 2)
        {
            std::vector<float> mid (r.L.begin() + 12000, r.L.begin() + 40000);
            const float hz = estimatePitchHz (mid, SR);
            CHECK (std::fabs (12.0f * std::log2 (hz / midiToHz (64))) < 0.6f, "formant-lock pitch %.2f", hz);
        }
    }
}

TEST (user_sample_loading)
{
    std::vector<float> l (96000);
    for (size_t i = 0; i < l.size(); ++i) l[i] = 0.5f * std::sin (2.0f * kPi * 196.0f * (float) i / 48000.0f); // G3
    auto set = makeUserSet ("test", l, {}, 48000.0);
    CHECK (set->zones[0].rootKey == 55, "detected root %d", set->zones[0].rootKey);
}

// ------------------------------------------------------------------ synth / MIDI
TEST (pitch_tracking)
{
    Rig r; r.sineEngine1();
    r.run (48000, { Rig::on (69) });
    const float f = estimateFreq (r.L, 4800, 40000);
    CHECK (std::fabs (f - 440.0f) < 0.6f, "A4 measured %.3f", f);
    Rig r2; r2.sineEngine1(); r2.s.setParam (E1_Oct, 1); r2.s.setParam (E1_Semi, -5);
    r2.run (48000, { Rig::on (69) });
    const float f2 = estimateFreq (r2.L, 4800, 40000);
    CHECK (std::fabs (f2 - 440.0f * std::pow (2.0f, 7.0f / 12.0f)) < 1.0f, "tuned %.3f", f2);
}

TEST (midi_input_sustain_and_bend)
{
    Rig r; r.sineEngine1(); r.s.setParam (AmpR, 0.05f);
    r.run (4800, { Rig::on (60), Rig::on (64), Rig::on (67) });
    CHECK (r.s.activeVoiceCount.load() == 3, "voices %d", r.s.activeVoiceCount.load());
    r.run (4800, { Rig::cc (64, 1.0f), Rig::off (60, 10), Rig::off (64, 10), Rig::off (67, 10) });
    r.run (24000);
    CHECK (r.s.activeVoiceCount.load() == 3, "sustain holds %d", r.s.activeVoiceCount.load());
    r.run (24000, { Rig::cc (64, 0.0f) });
    CHECK (r.s.activeVoiceCount.load() == 0, "pedal up releases %d", r.s.activeVoiceCount.load());
    // pitch bend +1 = +2 semitones
    Rig b; b.sineEngine1();
    b.run (48000, { Rig::on (69), { MidiEvent::PitchBend, 1, 0, 0, 1.0f, 0 } });
    const float f = estimateFreq (b.L, 9600, 30000);
    CHECK (std::fabs (f - 440.0f * std::pow (2.0f, 2.0f / 12.0f)) < 1.0f, "bend freq %.2f", f);
}

TEST (mpe_per_note_bend)
{
    Rig r; r.sineEngine1(); r.s.setParam (MpeOn, 1); r.s.setParam (MpeRange, 48);
    // note on channel 2 bent +0.25 (= +12 st); note on channel 3 unbent
    r.run (48000, { { MidiEvent::PitchBend, 2, 0, 0, 0.25f, 0 }, Rig::on (57, 0.8f, 0, 2) });
    const float f = estimateFreq (r.L, 9600, 30000);
    CHECK (std::fabs (f - 440.0f) < 1.0f, "MPE bend result %.2f", f);
}

TEST (voice_stealing)
{
    Rig r; r.sineEngine1(); r.s.setParam (Polyphony, 4);
    std::vector<MidiEvent> ev;
    for (int k = 0; k < 10; ++k) ev.push_back (Rig::on (48 + k, 0.8f, k * 100));
    r.run (9600, ev);
    CHECK (r.s.activeVoiceCount.load() <= 4, "voices after steal %d", r.s.activeVoiceCount.load());
    float maxStep = 0; for (size_t i = 1; i < r.L.size(); ++i) maxStep = std::max (maxStep, std::fabs (r.L[i] - r.L[i - 1]));
    CHECK (maxStep < 0.2f, "steal click %.3f", maxStep);
}

TEST (mono_legato_glide)
{
    Rig r; r.sineEngine1(); r.s.setParam (PlayMode, 2); r.s.setParam (Glide, 0.2f);
    r.run (48000, { Rig::on (57), Rig::on (69, 0.8f, 9600) });
    CHECK (r.s.activeVoiceCount.load() == 1, "legato voices %d", r.s.activeVoiceCount.load());
    const float early = estimateFreq (r.L, 9700, 900), late = estimateFreq (r.L, 30000, 15000);
    CHECK (early < 400.0f && std::fabs (late - 440.0f) < 1.5f, "glide early %.1f late %.1f", early, late);
}

// ------------------------------------------------------------------ modulation
TEST (modulation_routing)
{
    Rig r; r.sineEngine1();
    r.s.setParam (Lfo1_Wave, 4); r.s.setParam (Lfo1_Rate, 2.0f); // square 2 Hz
    r.s.setParam (Mod1_Src, SrcLfo1); r.s.setParam (Mod1_Dst, DstPitch); r.s.setParam (Mod1_Amt, 1.0f / 24.0f); // ±1 st
    r.run (48000, { Rig::on (69) });
    const float a = estimateFreq (r.L, 2400, 9000), b = estimateFreq (r.L, 14400, 9000);
    const float ratio = std::max (a, b) / std::min (a, b);
    CHECK (std::fabs (ratio - std::pow (2.0f, 2.0f / 12.0f)) < 0.01f, "LFO square ±1 st ratio %.4f (a %.1f b %.1f)", ratio, a, b);
    // shaping
    ModSlot s; s.src = SrcModWheel; s.unipolar = true; s.curve = 1;
    CHECK (std::fabs (ModMatrix::shape (0.5f, s) - 0.25f) < 1e-5f, "exp curve");
    s.unipolar = false; s.curve = 0;
    CHECK (std::fabs (ModMatrix::shape (0.0f, s) + 1.0f) < 1e-5f, "bipolar conversion of unipolar source");
}

TEST (arpeggiator_and_sequencer)
{
    Arpeggiator a; ArpSettings s; s.mode = 0; s.sync = true; s.div = 13; s.gate = 0.5f; // 1/16
    Transport tr; tr.bpm = 120; tr.playing = true; tr.hasPpq = true; tr.ppqAtBlockStart = 0.0;
    a.noteOn (60, 0.8f, s); a.noteOn (64, 0.8f, s); a.noteOn (67, 0.8f, s);
    std::vector<int> notes;
    MidiEvent out[64];
    for (int b = 0; b < 48; ++b)
    {
        const int k = a.process (1000, SR, tr, s, out, 64);
        for (int i = 0; i < k; ++i) if (out[i].type == MidiEvent::NoteOn) notes.push_back (out[i].data1);
        tr.ppqAtBlockStart += 1000.0 / SR * 2.0;
    }
    CHECK (notes.size() == 8, "16ths in 1 s (2 beats) at 120 bpm: %zu", notes.size());
    bool pattern = notes.size() >= 6 && notes[0] == 60 && notes[1] == 64 && notes[2] == 67 && notes[3] == 60;
    CHECK (pattern, "up pattern");
    // down
    Arpeggiator d; s.mode = 1; d.noteOn (60, 0.8f, s); d.noteOn (64, 0.8f, s);
    tr.ppqAtBlockStart = 0.0; notes.clear();
    for (int b = 0; b < 24; ++b) { const int k = d.process (1000, SR, tr, s, out, 64); for (int i = 0; i < k; ++i) if (out[i].type == MidiEvent::NoteOn) notes.push_back (out[i].data1); tr.ppqAtBlockStart += 1000.0 / SR * 2.0; }
    CHECK (notes.size() > 2 && notes[0] == 64 && notes[1] == 60, "down pattern");

    StepSequencer q; SeqSettings ss; ss.length = 4; ss.div = 13; ss.smooth = 0;
    for (int k = 0; k < 16; ++k) { ss.value[k] = (float) (k % 4) * 0.25f; ss.prob[k] = 1; ss.ratchet[k] = 1; }
    Transport t2; t2.bpm = 120; t2.playing = true; t2.hasPpq = true;
    std::set<int> steps;
    for (int b = 0; b < 1500; ++b) { q.setPpqOffset (0); q.advance (64, SR, t2, ss); steps.insert (q.currentStep()); t2.ppqAtBlockStart += 64.0 / SR * 2.0; }
    CHECK (steps.size() == 4, "sequencer visited %zu steps", steps.size());
}

// ------------------------------------------------------------------ effects
TEST (effects_processing)
{
    FXChain fx; fx.prepare ((float) SR, 128);
    Preset p; // defaults
    const int onIds[16] = { RvbOn, DlyOn, TdlOn, ChoOn, FlaOn, PhaOn, SatOn, DstOn, CrsOn, StuOn, GliOn, DrfOn, WidOn, EqOn, CmpOn, GrnOn };
    Transport tr; tr.bpm = 120;
    for (int k = 0; k < 16; ++k)
    {
        float pv[NumParams];
        for (int i = 0; i < NumParams; ++i) pv[i] = p.values[(size_t) i];
        for (int id : onIds) pv[id] = 0;
        pv[onIds[k]] = 1;
        pv[EqLowG] = 6; pv[StuMix] = 1; pv[GliChance] = 1;
        fx.reset();
        fx.update (pv, tr, {});
        Rng rng (3);
        double diff = 0; bool finite = true; float mx = 0;
        for (int b = 0; b < 400; ++b)
        {
            float L[128], R[128], L0[128];
            for (int i = 0; i < 128; ++i) { L[i] = L0[i] = 0.3f * std::sin ((float) (b * 128 + i) * 0.031f) + 0.05f * rng.bi(); R[i] = 0.3f * std::cos ((float) (b * 128 + i) * 0.047f); }
            fx.process (L, R, 128, tr);
            for (int i = 0; i < 128; ++i) { diff += std::fabs (L[i] - L0[i]); finite = finite && std::isfinite (L[i]) && std::isfinite (R[i]); mx = std::max (mx, std::fabs (L[i])); }
        }
        CHECK (finite && mx < 4.0f, "fx %s unstable (max %.2f)", choices::fxNames[k], mx);
        CHECK (diff > 1.0, "fx %s had no audible effect (diff %.3f)", choices::fxNames[k], diff);
    }
}

TEST (stereo_output)
{
    Rig r; r.sineEngine1(); r.s.setParam (E1_Pan, 0.9f);
    r.run (24000, { Rig::on (60) });
    double el = 0, er = 0; for (size_t i = 4800; i < r.L.size(); ++i) { el += r.L[i] * r.L[i]; er += r.R[i] * r.R[i]; }
    CHECK (er > el * 10.0, "pan right L %.3g R %.3g", el, er);
}

TEST (parameter_automation_is_smooth)
{
    Rig r; r.sineEngine1();
    r.run (4800, { Rig::on (45) });
    float maxStep = 0;
    for (int b = 0; b < 200; ++b)
    {
        r.s.setParam (E1_Vol, (b & 1) ? 0.0f : -30.0f);
        r.s.setParam (MasterVol, (b & 2) ? 0.0f : -20.0f);
        const size_t base = r.L.size();
        r.run (128);
        for (size_t i = base; i < r.L.size(); ++i) maxStep = std::max (maxStep, std::fabs (r.L[i] - r.L[i - 1]));
    }
    // 110 Hz sine at unity has a max per-sample step of ~0.0144; allow headroom for gain ramps
    CHECK (maxStep < 0.06f, "automation zipper step %.4f", maxStep);
}

// ------------------------------------------------------------------ presets
TEST (preset_serialization)
{
    Preset p = makeFactoryPreset (123);
    const std::string js = presetToJson (p);
    Preset q;
    std::string err;
    CHECK (presetFromJson (js, q, &err), "parse %s", err.c_str());
    int mismatch = 0;
    for (int i = 0; i < NumParams; ++i) if (std::fabs (p.values[(size_t) i] - q.values[(size_t) i]) > 1e-4f * std::max (1.0f, std::fabs (p.values[(size_t) i]))) ++mismatch;
    CHECK (mismatch == 0 && q.name == p.name && q.category == p.category, "roundtrip mismatches %d", mismatch);
    // backward compatibility: old preset with few params + unknown ones
    const std::string old = "{ \"format\": \"VOXERA-PRESET\", \"version\": 1, \"name\": \"Old\", \"params\": { \"e1_cutoff\": 1234, \"not_a_param\": 5, \"master_vol\": -9 } }";
    Preset o; CHECK (presetFromJson (old, o), "old preset parse");
    CHECK (std::fabs (o.get (E1_Cutoff) - 1234.0f) < 1e-3f && std::fabs (o.get (MasterVol) + 9.0f) < 1e-4f, "values");
    CHECK (o.get (FmX) == paramDef (FmX).defV, "missing params default");
    Preset bad; CHECK (! presetFromJson ("{ \"name\": \"x\" }", bad), "non-voxera rejected");
    // out-of-range values are clamped
    Preset c; presetFromJson ("{ \"format\": \"VOXERA-PRESET\", \"params\": { \"e1_cutoff\": 999999, \"polyphony\": 7.6 } }", c);
    CHECK (c.get (E1_Cutoff) == 20000.0f && c.get (Polyphony) == 8.0f, "sanitise");
}

TEST (factory_presets_valid_unique_and_diverse)
{
    std::set<std::string> names;
    std::vector<Preset> all;
    int perCat[kNumFactoryCategories] {};
    for (int i = 0; i < kNumFactoryPresets; ++i)
    {
        Preset p = makeFactoryPreset (i);
        names.insert (p.name);
        ++perCat[factoryCategoryOf (i)];
        bool ok = true;
        for (int k = 0; k < NumParams; ++k) ok = ok && p.values[(size_t) k] == sanitiseValue (k, p.values[(size_t) k]);
        CHECK (ok, "preset %d has out-of-range values", i);
        all.push_back (p);
    }
    CHECK (names.size() == (size_t) kNumFactoryPresets, "unique names %zu", names.size());
    for (int c = 0; c < kNumFactoryCategories; ++c) CHECK (perCat[c] >= 33, "category %d count %d", c, perCat[c]);
    // diversity: normalised parameter distance between any two presets of the same category
    double minD = 1e9; int pairs = 0;
    for (int i = 0; i < kNumFactoryPresets; ++i)
        for (int j = i + 1; j < kNumFactoryPresets; ++j)
        {
            if (factoryCategoryOf (i) != factoryCategoryOf (j)) continue;
            double d = 0;
            for (int k = 0; k < NumParams; ++k)
            {
                const ParamDef& pd = paramDef (k);
                const double v = (all[(size_t) i].values[(size_t) k] - all[(size_t) j].values[(size_t) k]) / (pd.maxV - pd.minV);
                d += v * v;
            }
            minD = std::min (minD, std::sqrt (d)); ++pairs;
        }
    CHECK (minD > 0.45, "closest pair distance %.3f over %d pairs", minD, pairs);
}

TEST (factory_presets_render)
{
    // every preset must produce finite audio at a consistent loudness, below full scale
    std::vector<SampleSetPtr> sets (kNumSampleSets);
    for (int i = 0; i < kNumFactorySets; ++i) sets[(size_t) i] = renderFactorySet (i, 48000.0);
    int quiet = 0, loud = 0, nonFinite = 0, clipped = 0;
    float minDb = 0, maxDb = -200;
    for (int i = 0; i < kNumFactoryPresets; ++i)
    {
        Preset p = makeFactoryPreset (i);
        Synth s; s.prepare (SR, 512);
        for (int k = 0; k < NumParams; ++k) s.setParam (k, p.values[(size_t) k]);
        const int a = (int) p.get (SmpSet), b = (int) p.get (SmpSetB);
        s.sampleSlot (0).publish (sets[(size_t) std::min (a, kNumFactorySets - 1)], 0);
        s.sampleSlot (1).publish (sets[(size_t) std::min (b, kNumFactorySets - 1)], 0);
        Transport tr; tr.bpm = 120; tr.playing = true; tr.hasPpq = true;
        std::vector<float> L (512), R (512);
        double win = 0, best = 0; int wc = 0; float pk = 0; bool fin = true;
        const int blocks = (int) (3.0 * SR / 512);
        for (int bI = 0; bI < blocks; ++bI)
        {
            MidiEvent ev[3]; int n = 0;
            if (bI == 0) { ev[n++] = Rig::on (57); ev[n++] = Rig::on (64); ev[n++] = Rig::on (69); }
            s.process (L.data(), R.data(), 512, ev, n, tr);
            tr.ppqAtBlockStart += 512.0 / SR * 2.0;
            for (int k = 0; k < 512; ++k)
            {
                const float l = L[(size_t) k], r = R[(size_t) k];
                fin = fin && std::isfinite (l) && std::isfinite (r);
                pk = std::max (pk, std::max (std::fabs (l), std::fabs (r)));
                win += 0.5 * ((double) l * l + (double) r * r);
                if (++wc == 4800) { best = std::max (best, win / wc); win = 0; wc = 0; }
            }
        }
        const float db = (float) (10.0 * std::log10 (best + 1e-12));
        minDb = std::min (minDb, db); maxDb = std::max (maxDb, db);
        if (! fin) { ++nonFinite; std::printf ("  preset %d (%s) non-finite\n", i, p.name.c_str()); }
        if (db < -30.0f) { ++quiet; std::printf ("  preset %d (%s) quiet %.1f dB\n", i, p.name.c_str(), db); }
        if (db > -8.0f) { ++loud; std::printf ("  preset %d (%s) loud %.1f dB\n", i, p.name.c_str(), db); }
        if (pk > 0.985f) ++clipped;
    }
    std::printf ("  loudness range (max 100 ms RMS): %.1f .. %.1f dBFS\n", minDb, maxDb);
    CHECK (nonFinite == 0, "non-finite presets %d", nonFinite);
    CHECK (quiet == 0 && loud == 0, "quiet %d loud %d", quiet, loud);
    CHECK (clipped <= 5, "presets reaching the safety limiter %d", clipped);
}

int main (int argc, char** argv)
{
    const char* only = argc > 1 ? argv[1] : nullptr;
    for (auto& t : registry())
    {
        if (only && t.first.find (only) == std::string::npos) continue;
        const int before = gFailures;
        const auto t0 = std::chrono::steady_clock::now();
        t.second();
        const double dt = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("[%s] %s (%.2fs)\n", gFailures == before ? " OK " : "FAIL", t.first.c_str(), dt);
    }
    std::printf ("\n%d checks, %d failures\n", gChecks, gFailures);
    return gFailures == 0 ? 0 : 1;
}
