// VOXERA – LFO (8 waveforms, sync, phase, fade-in, retrigger, one-shot, stereo phase)
#pragma once
#include "../DSP/Common.h"
#include "../Core/Params.h"

namespace vox
{
enum class LfoWave : int { Sine = 0, Triangle, Saw, RevSaw, Square, SampleHold, Random, Steps };

struct LfoSettings
{
    LfoWave wave = LfoWave::Sine;
    float rateHz = 1.0f;      // resolved (free or tempo synced)
    float phaseOffset = 0.0f; // 0..1
    float fadeSec = 0.0f;
    bool retrig = true, oneShot = false;
    float stereo = 0.0f;      // additional phase for the right channel (0..0.5)
    float steps[kLfoCustomSteps] = { 1, 0.5f, -0.25f, 0.75f, -1, 0.25f, -0.5f, 0 };
};

class Lfo
{
public:
    void setSeed (uint32_t s) noexcept { rng.seed (s); shValue = rng.bi(); rA = rng.bi(); rB = rng.bi(); }

    void noteOn (const LfoSettings& s, float globalPhase) noexcept
    {
        phase = s.retrig ? 0.0f : globalPhase;
        fade = s.fadeSec > 0.0f ? 0.0f : 1.0f;
        done = false;
        if (s.retrig) { shValue = rng.bi(); rA = rng.bi(); rB = rng.bi(); }
    }

    /** Advance by 'samples' and compute the current output for L and R. */
    void advance (const LfoSettings& s, int samples, float sr) noexcept
    {
        if (! done)
        {
            phase += s.rateHz * (float) samples / sr;
            if (phase >= 1.0f)
            {
                if (s.oneShot) { phase = 1.0f; done = true; }
                else
                {
                    phase -= std::floor (phase);
                    shValue = rng.bi();
                    rA = rB; rB = rng.bi();
                }
            }
        }
        if (fade < 1.0f) fade = std::min (1.0f, fade + (float) samples / (std::max (0.001f, s.fadeSec) * sr));
        valueL = evaluate (s, phase + s.phaseOffset) * fade;
        valueR = s.stereo > 0.0f ? evaluate (s, phase + s.phaseOffset + s.stereo) * fade : valueL;
    }

    float evaluate (const LfoSettings& s, float p) const noexcept
    {
        if (done && s.oneShot) p = 0.999f + s.phaseOffset;
        p -= std::floor (p);
        switch (s.wave)
        {
            case LfoWave::Sine:       return std::sin (kTwoPi * p);
            case LfoWave::Triangle:   return p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p;
            case LfoWave::Saw:        return 2.0f * p - 1.0f;
            case LfoWave::RevSaw:     return 1.0f - 2.0f * p;
            case LfoWave::Square:     return p < 0.5f ? 1.0f : -1.0f;
            case LfoWave::SampleHold: return shValue;
            case LfoWave::Random:     { const float c = 0.5f - 0.5f * std::cos (kPi * phase); return lerp (rA, rB, c); }
            case LfoWave::Steps:      return s.steps[std::min (kLfoCustomSteps - 1, (int) (p * kLfoCustomSteps))];
        }
        return 0.0f;
    }

    float phase = 0.0f, valueL = 0.0f, valueR = 0.0f;

private:
    Rng rng;
    float fade = 1.0f, shValue = 0.0f, rA = 0.0f, rB = 0.0f;
    bool done = false;
};
} // namespace vox
