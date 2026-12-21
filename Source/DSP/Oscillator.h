// VOXERA – band-limited oscillators (PolyBLEP / PolyBLAMP)
#pragma once
#include "Common.h"

namespace vox
{
enum class Wave : int { Sine = 0, Triangle, Saw, Square, Pulse, Variable };

/** Band-limited phase-accumulator oscillator. phase in [0,1). */
struct BLOscillator
{
    float phase = 0.0f;
    float inc   = 0.0f;   // cycles per sample
    bool wrapped = false; // true for the sample on which the phase wrapped (for hard sync)
    float wrapFrac = 0.0f;

    void setFrequency (float hz, float sampleRate) noexcept { inc = clamp (hz / sampleRate, 0.0f, 0.49f); }
    void reset (float p = 0.0f) noexcept { phase = p - std::floor (p); }

    static inline float sine (float t) noexcept { return std::sin (kTwoPi * t); }

    static inline float saw (float t, float dt) noexcept { return 2.0f * t - 1.0f - polyBlep (t, dt); }

    static inline float pulse (float t, float dt, float pw) noexcept
    {
        float v = t < pw ? 1.0f : -1.0f;
        v += polyBlep (t, dt);
        float t2 = t + 1.0f - pw; t2 -= std::floor (t2);
        v -= polyBlep (t2, dt);
        return v;
    }

    static inline float tri (float t, float dt) noexcept
    {
        float v = t < 0.5f ? (4.0f * t - 1.0f) : (3.0f - 4.0f * t);
        float t2 = t + 0.5f; t2 -= std::floor (t2);
        v += 4.0f * dt * (polyBlamp (t, dt) - polyBlamp (t2, dt));
        return v;
    }

    /** Continuous morph sine → triangle → saw → square for shape in [0,1]. */
    static inline float variable (float t, float dt, float shape) noexcept
    {
        const float s = clamp (shape, 0.0f, 1.0f) * 3.0f;
        const int seg = std::min (2, (int) s);
        const float f = s - (float) seg;
        switch (seg)
        {
            case 0:  return lerp (sine (t), tri (t, dt), f);
            case 1:  return lerp (tri (t, dt), saw (t, dt), f);
            default: return lerp (saw (t, dt), pulse (t, dt, 0.5f), f);
        }
    }

    /** Evaluate the waveform at phase t (+ phase modulation offset), without advancing. */
    static inline float evaluate (Wave w, float t, float dt, float pw, float shape) noexcept
    {
        switch (w)
        {
            case Wave::Sine:     return sine (t);
            case Wave::Triangle: return tri (t, dt);
            case Wave::Saw:      return saw (t, dt);
            case Wave::Square:   return pulse (t, dt, 0.5f);
            case Wave::Pulse:    return pulse (t, dt, pw);
            case Wave::Variable: return variable (t, dt, shape);
        }
        return 0.0f;
    }

    /** Render one sample and advance. pmOffset in cycles (phase modulation). fmRatio multiplies the increment. */
    inline float tick (Wave w, float pw, float shape, float pmOffset = 0.0f, float fmRatio = 1.0f) noexcept
    {
        float dt = clamp (inc * fmRatio, 0.0f, 0.49f);
        float t = phase;
        if (pmOffset != 0.0f) { t += pmOffset; t -= std::floor (t); }
        const float out = evaluate (w, t, dt, pw, shape);
        phase += dt;
        wrapped = false;
        if (phase >= 1.0f) { phase -= 1.0f; wrapped = true; wrapFrac = dt > 0 ? phase / dt : 0.0f; }
        return out;
    }

    /** Hard-sync this oscillator to a master that just wrapped. ratio = slaveInc/masterInc. */
    inline void hardSync (float masterWrapFrac, float slaveInc) noexcept
    {
        phase = masterWrapFrac * slaveInc;
        phase -= std::floor (phase);
    }
};

} // namespace vox
