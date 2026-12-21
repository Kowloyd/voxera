// VOXERA – 16-step modulation sequencer (values, probability, ratchets, swing, smoothing, host sync)
#pragma once
#include "../Core/Transport.h"
#include "../Core/Params.h"
#include "../DSP/Common.h"

namespace vox
{
struct SeqSettings
{
    bool run = true;
    int div = 13, length = 16;
    float swing = 0.0f, smooth = 0.1f;
    float value[kNumSeqSteps] {}, prob[kNumSeqSteps] {};
    int ratchet[kNumSeqSteps] {};
};

class StepSequencer
{
public:
    void reset() noexcept { freePos = 0; currentStepIndex = -1; out = 0; target = 0; }
    void restart() noexcept { freePos = 0; currentStepIndex = -1; }

    /** Advance by n samples at control rate; returns the smoothed output in [-1,1]. */
    float advance (int n, double sr, const Transport& tr, const SeqSettings& s) noexcept
    {
        if (! s.run) { out += (0.0f - out) * 0.05f; return out; }
        const double bpm = tr.bpm > 1.0 ? tr.bpm : 120.0;
        const double stepBeats = divisionToBeats (s.div);
        double posSteps;
        if (tr.playing && tr.hasPpq) posSteps = (tr.ppqAtBlockStart + ppqOffset) / stepBeats;
        else { freePos += (double) n / sr * (bpm / 60.0) / stepBeats; posSteps = freePos; }

        const int len = clamp (s.length, 1, kNumSeqSteps);
        long k = (long) std::floor (posSteps);
        double frac = posSteps - (double) k;
        // swing: odd steps start late
        const double sw = s.swing * 0.5;
        if ((k & 1) && frac < sw) { --k; frac = 1.0; }
        else if (k & 1) frac = (frac - sw) / (1.0 - sw);
        const int idx = (int) (((k % len) + len) % len);

        if (idx != currentStepIndex)
        {
            currentStepIndex = idx;
            gateOpen = rng.uni() < s.prob[idx];
        }
        float v = gateOpen ? s.value[idx] : 0.0f;
        const int r = clamp (s.ratchet[idx], 1, 4);
        if (r > 1 && gateOpen)
        {
            const double sub = frac * (double) r;
            const double subFrac = sub - std::floor (sub);
            if (subFrac > 0.55) v *= 0.15f;
        }
        target = v;
        const float coeff = 1.0f - std::pow (clamp (s.smooth, 0.0f, 0.99f), 0.35f);
        out += (target - out) * std::max (0.02f, coeff);
        return out;
    }

    /** Called by the synth within a block so that positions are evaluated mid-block. */
    void setPpqOffset (double o) noexcept { ppqOffset = o; }
    int currentStep() const noexcept { return currentStepIndex; }
    float output() const noexcept { return out; }

private:
    double freePos = 0, ppqOffset = 0;
    int currentStepIndex = -1;
    bool gateOpen = true;
    float out = 0, target = 0;
    Rng rng { 0x5EEDu };
};
} // namespace vox
