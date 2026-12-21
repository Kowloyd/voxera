// VOXERA – Engine 1: analog-modelled oscillator section (per voice)
#pragma once
#include "../../DSP/Oscillator.h"

namespace vox
{
constexpr int kMaxUnison = 8;

struct AnalogSettings
{
    Wave w1 = Wave::Saw, w2 = Wave::Saw, w3 = Wave::Square;
    float shape1 = 0.5f, pw1 = 0.5f;
    bool sync = false;
    float l1 = 0.8f, l2 = 0.6f, l3 = 0.0f;
    float osc2Semi = 0, osc2Fine = 0, osc2Fm = 0;
    float osc3Oct = -1, osc3Detune = 0;
    float subLevel = 0; int subOct = 1;
    float noiseLevel = 0; bool pinkNoise = false;
    int unison = 1; float uniDetune = 0.2f, uniSpread = 0.7f;
    float drift = 0.2f, ring = 0, phaseMod = 0, crossMod = 0;
};

struct AnalogMods
{
    float pitchSt = 0;     // global pitch (incl. note, glide, bend) in MIDI note units
    float osc1St = 0, osc2St = 0;
    float pwMod = 0, mixMod = 0;
};

class AnalogVoice
{
public:
    void start (uint32_t seed, bool resetPhase) noexcept
    {
        rng.seed (seed);
        for (int u = 0; u < kMaxUnison; ++u)
        {
            if (resetPhase) { o1[u].reset (rng.uni()); o2[u].reset (rng.uni()); }
            driftVal[u] = rng.bi() * 0.5f;
            driftTarget[u] = rng.bi();
        }
        if (resetPhase) { o3.reset (rng.uni()); sub.reset (0.0f); }
        pink.reset();
        noteDrift = rng.bi();
    }

    /** Render n samples (n <= block size) and ADD into L/R. */
    void render (float* L, float* R, int n, const AnalogSettings& s, const AnalogMods& m, float sr) noexcept
    {
        const int U = clamp (s.unison, 1, kMaxUnison);

        // ---- control-rate drift update (slow random walk per unison voice)
        const float driftCents = s.drift * 14.0f;
        for (int u = 0; u < U; ++u)
        {
            if (rng.uni() < 0.02f) driftTarget[u] = rng.bi();
            driftVal[u] += (driftTarget[u] - driftVal[u]) * 0.01f;
        }

        const float baseNote = m.pitchSt + noteDrift * s.drift * 0.06f;
        const float pw = clamp (s.pw1 + m.pwMod, 0.05f, 0.95f);
        const float mix = clamp (m.mixMod, -1.0f, 1.0f);
        const float g1 = s.l1 * (mix > 0 ? 1.0f - mix : 1.0f), g2 = s.l2 * (mix < 0 ? 1.0f + mix : 1.0f);
        const float uniNorm = 1.0f / std::sqrt ((float) U);

        float gl[kMaxUnison], gr[kMaxUnison];
        for (int u = 0; u < U; ++u)
        {
            const float pos = U == 1 ? 0.0f : (-1.0f + 2.0f * (float) u / (float) (U - 1)) * s.uniSpread;
            gl[u] = std::sqrt (0.5f * (1.0f - pos)) * uniNorm * 1.4142f;
            gr[u] = std::sqrt (0.5f * (1.0f + pos)) * uniNorm * 1.4142f;
            const float detCents = U == 1 ? 0.0f : (-1.0f + 2.0f * (float) u / (float) (U - 1)) * s.uniDetune * 50.0f;
            const float noteU = baseNote + (detCents + driftVal[u] * driftCents) * 0.01f;
            o1[u].setFrequency (midiToHz (noteU + m.osc1St), sr);
            o2[u].setFrequency (midiToHz (noteU + s.osc2Semi + s.osc2Fine * 0.01f + m.osc2St), sr);
        }
        o3.setFrequency (midiToHz (baseNote + 12.0f * s.osc3Oct + s.osc3Detune * 0.01f + driftVal[0] * driftCents * 0.01f), sr);
        sub.setFrequency (midiToHz (baseNote - 12.0f * (float) (s.subOct + 1)), sr);

        const bool needO3 = s.l3 > 0.0f || s.osc2Fm > 0.0f || s.crossMod > 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float o3v = 0.0f;
            if (needO3)
            {
                const float fmBack = s.crossMod * 0.35f * lastO1;
                o3v = o3.tick (s.w3, 0.5f, 0.5f, fmBack);
            }
            float accL = 0.0f, accR = 0.0f;
            for (int u = 0; u < U; ++u)
            {
                const float fmRatio = s.osc2Fm > 0.0f ? std::max (0.0f, 1.0f + s.osc2Fm * 2.0f * o3v) : 1.0f;
                const float v2 = o2[u].tick (s.w2, 0.5f, 0.5f, 0.0f, fmRatio);
                if (s.sync && o2[u].wrapped) o1[u].hardSync (o2[u].wrapFrac, o1[u].inc);
                const float pm = s.phaseMod * 0.5f * v2 + s.crossMod * 0.25f * o3v;
                const float v1 = o1[u].tick (s.w1, pw, s.shape1, pm);
                if (u == 0) lastO1 = v1;
                const float sig = v1 * g1 + v2 * g2 + v1 * v2 * s.ring;
                accL += sig * gl[u];
                accR += sig * gr[u];
            }
            float mono = o3v * s.l3;
            if (s.subLevel > 0.0f) mono += sub.tick (Wave::Square, 0.5f, 0.5f) * s.subLevel * 0.7f;
            if (s.noiseLevel > 0.0f)
            {
                const float w = rng.bi();
                mono += (s.pinkNoise ? pink.process (w) * 2.5f : w) * s.noiseLevel * 0.5f;
            }
            L[i] += (accL + mono) * 0.5f;
            R[i] += (accR + mono) * 0.5f;
        }
    }

private:
    BLOscillator o1[kMaxUnison], o2[kMaxUnison], o3, sub;
    float driftVal[kMaxUnison] {}, driftTarget[kMaxUnison] {};
    float noteDrift = 0.0f, lastO1 = 0.0f;
    PinkFilter pink;
    Rng rng;
};
} // namespace vox
