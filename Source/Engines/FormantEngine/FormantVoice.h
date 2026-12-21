// VOXERA – Engine 3: real-time formant / vocal-morph synthesis (no samples)
#pragma once
#include "../../Filters/Filters.h"

namespace vox
{
struct FormantSettings
{
    float x = 0, y = 0.4f, shiftSt = 0, bwMul = 1, intensity = 0.85f;
    float move = 0.1f, moveRate = 0.3f, character = 0.5f, breath = 0.15f, reso = 0.5f, bright = 0.0f;
    int source = 0; // 0 glottal, 1 bright saw, 2 hollow pulse
    float noise = 0.05f, vib = 0.15f, vibRate = 5.2f, ensemble = 0.0f;
};

struct FormantMods
{
    float noteSt = 60, shiftSt = 0, x = 0, y = 0, breath = 0;
};

class FormantVoice
{
public:
    static constexpr int kMaxEns = 4;

    void start (uint32_t seed) noexcept
    {
        rng.seed (seed);
        for (int e = 0; e < kMaxEns; ++e) { phase[e] = rng.uni(); det[e] = rng.bi(); }
        vibPhase = rng.uni();
        movePhase[0] = rng.uni(); movePhase[1] = rng.uni(); movePhase[2] = rng.uni();
        bankL.reset(); bankR.reset();
        tiltL.z = tiltR.z = 0; srcLp.z = 0;
        age = 0;
    }

    void render (float* L, float* R, int n, const FormantSettings& s, const FormantMods& m, float sr) noexcept
    {
        // ---- control rate: vowel position, movement, formant set
        const float t = (float) n / sr;
        movePhase[0] += s.moveRate * t; movePhase[1] += s.moveRate * 1.37f * t; movePhase[2] += s.moveRate * 0.71f * t;
        for (auto& p : movePhase) p -= std::floor (p);
        const float mv = s.move;
        const float x = clamp (s.x + m.x + mv * 0.25f * std::sin (kTwoPi * movePhase[0]), 0.0f, 1.0f);
        const float y = clamp (s.y + m.y + mv * 0.15f * std::sin (kTwoPi * movePhase[1]), 0.0f, 1.0f);
        const float shift = semitonesToRatio (s.shiftSt + m.shiftSt + mv * 1.5f * std::sin (kTwoPi * movePhase[2]));
        FormantSet fs = vowelAt (x, y);
        // intensity: flatten formant gains toward equal (less vocal) at low settings
        for (int k = 0; k < 5; ++k) fs.gain[k] = lerp (0.35f, fs.gain[k], s.intensity);
        bankL.set (fs, shift, s.bwMul, s.reso, sr);
        const bool ens = s.ensemble > 0.001f;
        if (ens) bankR.set (fs, shift * 1.012f, s.bwMul * 1.05f, s.reso, sr);
        tiltL.setCutoff (900.0f, sr); tiltR.a = tiltL.a;
        srcLp.setCutoff (800.0f + 7000.0f * s.character, sr);

        // vibrato with delayed onset (natural singing)
        vibPhase += s.vibRate * t; vibPhase -= std::floor (vibPhase);
        const float vibOn = clamp ((float) age / (0.35f * sr), 0.0f, 1.0f);
        age += n;
        const float vibSt = s.vib * 0.6f * vibOn * std::sin (kTwoPi * vibPhase);
        const float baseHz = midiToHz (m.noteSt + vibSt);

        const int numSrc = ens ? kMaxEns : 1;
        float inc[kMaxEns];
        for (int e = 0; e < numSrc; ++e)
            inc[e] = clamp (baseHz * semitonesToRatio (e == 0 ? 0.0f : det[e] * s.ensemble * 0.25f) / sr, 0.0f, 0.45f);

        const float oq = 0.75f - 0.35f * s.character; // open quotient
        const float breath = clamp (s.breath + m.breath, 0.0f, 1.0f);
        const float flat = 1.0f - s.intensity;
        const float br = s.bright;

        for (int i = 0; i < n; ++i)
        {
            float excL = 0.0f, excR = 0.0f;
            for (int e = 0; e < numSrc; ++e)
            {
                float p = phase[e];
                float v = 0.0f, gate = 0.0f;
                switch (s.source)
                {
                    case 0:
                    {
                        if (p < oq) { const float tt = p / oq; v = 2.0f * tt - 3.0f * tt * tt; gate = std::sin (kPi * tt); }
                        // band-limit the glottal-closure step (-1 -> 0) with a PolyBLEP residual
                        float tc = p - oq; if (tc < 0.0f) tc += 1.0f;
                        v += 0.5f * polyBlep (tc, inc[e]);
                        break;
                    }
                    case 1: v = BLOscillator::saw (p, inc[e]) * 0.7f; gate = 0.5f; break;
                    default: v = BLOscillator::pulse (p, inc[e], 0.3f) * 0.6f; gate = p < 0.3f ? 1.0f : 0.0f; break;
                }
                p += inc[e]; if (p >= 1.0f) p -= 1.0f; phase[e] = p;
                const float white = rng.bi();
                const float asp = white * (breath * (0.3f + 0.7f * gate) * 0.6f + s.noise * 0.5f);
                const float sig = v + asp;
                if (! ens || e == 0 || e == 2) excL += sig;
                if (! ens || e == 1 || e == 3 || e == 0) excR += sig * (ens && e == 0 ? 0.6f : 1.0f);
            }
            excL = srcLp.process (excL) * 0.6f + excL * 0.4f;
            if (! ens) excR = excL;

            float yl = bankL.process (excL);
            float yr = ens ? bankR.process (excR) : yl;
            yl = lerp (yl, excL * 0.4f, flat * 0.5f);
            yr = lerp (yr, excR * 0.4f, flat * 0.5f);
            // spectral brightness tilt
            const float lpL = tiltL.process (yl), lpR = ens ? tiltR.process (yr) : lpL;
            yl = yl + br * (yl - lpL) * 0.9f;
            yr = yr + br * (yr - lpR) * 0.9f;
            L[i] += yl * 2.6f;
            R[i] += yr * 2.6f;
        }
    }

private:
    FormantBank bankL, bankR;
    OnePole tiltL, tiltR, srcLp;
    float phase[kMaxEns] {}, det[kMaxEns] {};
    float vibPhase = 0, movePhase[3] {};
    int age = 0;
    Rng rng;
};
} // namespace vox
