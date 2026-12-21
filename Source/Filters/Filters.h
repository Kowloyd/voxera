// VOXERA – filter building blocks: TPT state-variable, nonlinear ladder, formant bank, vocal resonator, biquad
#pragma once
#include "../DSP/Common.h"
#include "VowelTables.h"

namespace vox
{
/** Zavalishin TPT state-variable filter (zero-delay feedback, stable under fast modulation). */
struct SVF
{
    float g = 0, k = 1.4f, a1 = 0, a2 = 0, a3 = 0;
    float ic1 = 0, ic2 = 0;
    float lp = 0, bp = 0, hp = 0;

    void setCoeffs (float cutoff, float q, float sr) noexcept
    {
        cutoff = clamp (cutoff, 10.0f, sr * 0.48f);
        g = std::tan (kPi * cutoff / sr);
        k = 1.0f / std::max (q, 0.02f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() noexcept { ic1 = ic2 = 0; }
    inline void process (float x) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
    inline float bandNorm() const noexcept { return bp * k; } // unity gain at centre
};

/** Resonance (0..1) → Q for SVF. */
inline float resoToQ (float r) noexcept { r = clamp (r, 0.0f, 1.0f); return 0.5f + r * r * 24.0f; }

/** 4-pole nonlinear transistor-ladder model (Huovilainen-style, one-sample feedback with tanh stages). */
struct Ladder
{
    float s[4] = { 0, 0, 0, 0 };
    float g = 0.1f, k = 0.0f, drive = 1.0f;
    void setCoeffs (float cutoff, float reso, float drv, float sr) noexcept
    {
        cutoff = clamp (cutoff, 10.0f, sr * 0.45f);
        const float wc = kTwoPi * cutoff / sr;
        g = 0.9892f * wc - 0.4342f * wc * wc + 0.1381f * wc * wc * wc - 0.0202f * wc * wc * wc * wc;
        g = clamp (g, 0.0f, 0.99f);
        k = clamp (reso, 0.0f, 1.0f) * 3.9f;
        drive = 1.0f + drv * 6.0f;
    }
    void reset() noexcept { s[0] = s[1] = s[2] = s[3] = 0; }
    inline float process (float x) noexcept
    {
        const float comp = 1.0f + 0.5f * k; // passband gain compensation
        float u = fastTanh (drive * x * comp - k * s[3]);
        for (int i = 0; i < 4; ++i)
        {
            s[i] += g * (fastTanh (u) - fastTanh (s[i]));
            u = s[i];
        }
        s[0] = flushDenormal (s[0]); s[3] = flushDenormal (s[3]);
        return s[3] / std::sqrt (drive);
    }
};

/** Parallel bank of 5 band-pass resonators (formant synthesis / formant filtering). */
struct FormantBank
{
    SVF f[5];
    float gain[5] = { 1, 0.5f, 0.3f, 0.2f, 0.1f };

    void set (const FormantSet& fs, float shiftRatio, float bwMul, float resoAmt, float sr) noexcept
    {
        for (int i = 0; i < 5; ++i)
        {
            const float fr = fs.freq[i] * shiftRatio;
            const float bw = std::max (8.0f, fs.bw[i] * bwMul * (1.6f - 1.2f * resoAmt));
            f[i].setCoeffs (fr, clamp (fr / bw, 0.5f, 80.0f), sr);
            gain[i] = fr < sr * 0.47f ? fs.gain[i] : 0.0f;
        }
    }
    void reset() noexcept { for (auto& x : f) x.reset(); }
    inline float process (float x) noexcept
    {
        float y = 0.0f;
        for (int i = 0; i < 5; ++i) { f[i].process (x); y += f[i].bandNorm() * gain[i]; }
        return y;
    }
};

/** Comb resonator tuned to the played pitch, with damping and formant-ish body. */
struct VocalResonator
{
    DelayLine line;
    OnePole damp;
    SVF body;
    float delaySamples = 100.0f, fb = 0.7f;
    void prepare (float sr) { line.prepare ((int) (sr / 20.0f) + 8); }
    void set (float noteHz, float cutoff, float reso, float sr) noexcept
    {
        delaySamples = clamp (sr / std::max (noteHz, 20.0f), 2.0f, (float) line.size() - 8.0f);
        fb = 0.55f + 0.44f * clamp (reso, 0.0f, 1.0f);
        damp.setCutoff (cutoff, sr);
        body.setCoeffs (clamp (cutoff * 0.35f, 200.0f, 3500.0f), 2.5f, sr);
    }
    void reset() noexcept { line.clear(); damp.z = 0; body.reset(); }
    inline float process (float x) noexcept
    {
        const float d = line.read (delaySamples);
        const float y = x + fb * damp.process (d);
        line.push (fastTanh (y));
        body.process (y);
        return 0.35f * y + 0.65f * body.bandNorm();
    }
};

enum class FilterType : int { LP12 = 0, LP24, LP36, HP, BP, Notch, Ladder, StateVariable, Formant, Resonator };

/** One channel of the per-engine multimode filter. Coefficients are refreshed at control rate. */
struct MultiFilter
{
    SVF svf[3];
    Ladder ladder;
    FormantBank formant;
    VocalResonator reso;
    FilterType type = FilterType::LP24;
    float drive = 0.0f, morph = 0.0f, bpGain = 1.0f;

    void prepare (float sr) { reso.prepare (sr); }
    void reset() noexcept { for (auto& s : svf) s.reset(); ladder.reset(); formant.reset(); reso.reset(); }

    void setType (FilterType t) noexcept { if (t != type) { type = t; reset(); } }

    void update (float cutoff, float resonance, float drv, float morphAmt, float noteHz, float sr) noexcept
    {
        drive = drv; morph = morphAmt;
        const float q = resoToQ (resonance);
        bpGain = std::sqrt (q * 2.0f); // energy compensation: narrower bands keep a similar loudness
        switch (type)
        {
            case FilterType::LP12: case FilterType::HP: case FilterType::BP: case FilterType::Notch: case FilterType::StateVariable:
                svf[0].setCoeffs (cutoff, q, sr); break;
            case FilterType::LP24:
                svf[0].setCoeffs (cutoff, 0.54f, sr); svf[1].setCoeffs (cutoff, std::max (0.54f, q * 1.3f), sr); break;
            case FilterType::LP36:
                svf[0].setCoeffs (cutoff, 0.52f, sr); svf[1].setCoeffs (cutoff, 0.71f, sr);
                svf[2].setCoeffs (cutoff, std::max (0.52f, q * 1.5f), sr); break;
            case FilterType::Ladder: ladder.setCoeffs (cutoff, resonance, drv, sr); break;
            case FilterType::Formant:
            {
                // cutoff (log 20..20k) selects the vowel; resonance sharpens
                const float pos = clamp (std::log (cutoff / 20.0f) / std::log (1000.0f), 0.0f, 1.0f);
                formant.set (vowelAt (pos, 0.45f), 1.0f, 1.0f - 0.6f * resonance, resonance, sr);
                break;
            }
            case FilterType::Resonator: reso.set (noteHz, cutoff, resonance, sr); break;
        }
    }

    inline float process (float x) noexcept
    {
        if (drive > 0.001f && type != FilterType::Ladder)
            x = fastTanh (x * (1.0f + drive * 5.0f)) / (1.0f + drive * 1.5f);
        switch (type)
        {
            case FilterType::LP12: svf[0].process (x); return svf[0].lp;
            case FilterType::LP24: svf[0].process (x); svf[1].process (svf[0].lp); return svf[1].lp;
            case FilterType::LP36: svf[0].process (x); svf[1].process (svf[0].lp); svf[2].process (svf[1].lp); return svf[2].lp;
            case FilterType::HP:   svf[0].process (x); return svf[0].hp;
            case FilterType::BP:   svf[0].process (x); return svf[0].bandNorm() * bpGain;
            case FilterType::Notch: svf[0].process (x); return svf[0].lp + svf[0].hp;
            case FilterType::StateVariable:
            {
                svf[0].process (x);
                const float m = morph * 2.0f; // 0 LP → 1 BP → 2 HP
                const float bp = svf[0].bandNorm() * bpGain;
                return m < 1.0f ? lerp (svf[0].lp, bp, m) : lerp (bp, svf[0].hp, m - 1.0f);
            }
            case FilterType::Ladder: return ladder.process (x);
            case FilterType::Formant: return formant.process (x) * 2.5f;
            case FilterType::Resonator: return reso.process (x * 0.5f);
        }
        return x;
    }
};

/** RBJ biquad (Direct Form II transposed) used by the EQ and utility filters. */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() noexcept { z1 = z2 = 0; }
    inline float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void setNorm (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }
    void lowShelf (float f, float gainDb, float sr) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * 3.141592653589793 * f / sr, c = std::cos (w), s = std::sin (w);
        const double alpha = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * alpha;
        setNorm (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                 (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (float f, float gainDb, float sr) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * 3.141592653589793 * f / sr, c = std::cos (w), s = std::sin (w);
        const double alpha = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * alpha;
        setNorm (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                 (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
    void peak (float f, float q, float gainDb, float sr) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * 3.141592653589793 * f / sr, c = std::cos (w), s = std::sin (w);
        const double alpha = s / (2 * q);
        setNorm (1 + alpha * A, -2 * c, 1 - alpha * A, 1 + alpha / A, -2 * c, 1 - alpha / A);
    }
    void lowPass (float f, float q, float sr) noexcept
    {
        const double w = 2 * 3.141592653589793 * clamp (f, 10.0f, sr * 0.49f) / sr, c = std::cos (w), s = std::sin (w), alpha = s / (2 * q);
        setNorm ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }
    void highPass (float f, float q, float sr) noexcept
    {
        const double w = 2 * 3.141592653589793 * clamp (f, 10.0f, sr * 0.49f) / sr, c = std::cos (w), s = std::sin (w), alpha = s / (2 * q);
        setNorm ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }
};

} // namespace vox
