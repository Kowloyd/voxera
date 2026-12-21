// VOXERA – 16-slot modulation matrix
#pragma once
#include "../Core/Params.h"
#include "../DSP/Common.h"

namespace vox
{
struct ModSlot
{
    int src = SrcNone, dst = DstNone;
    float amount = 0.0f;
    bool unipolar = false;
    int curve = 0;
    bool enabled = true;
};

/** Which sources are naturally bipolar (-1..1). The rest are 0..1. */
inline bool sourceIsBipolar (int s) noexcept
{
    switch (s)
    {
        case SrcLfo1: case SrcLfo2: case SrcLfo3: case SrcLfo4: case SrcPitchBend: case SrcRandom:
        case SrcKeyTrack: case SrcStepSeq: return true;
        default: return false;
    }
}

inline float applyCurve (float v, int curve) noexcept
{
    const float a = std::fabs (v), sgn = v < 0 ? -1.0f : 1.0f;
    float r;
    switch (curve)
    {
        case 1:  r = a * a; break;                         // exponential
        case 2:  r = std::sqrt (a); break;                 // logarithmic
        case 3:  r = a * a * (3.0f - 2.0f * a); break;     // S-curve
        case 4:  r = std::floor (a * 8.0f + 1.0e-4f) / 8.0f; break; // stepped
        default: r = a;
    }
    return r * sgn;
}

struct ModOutputs
{
    float d[NumModDests] {};
    float cutoffR = 0.0f; // right-channel cutoff modulation (LFO stereo phase)
    void clear() noexcept { for (auto& x : d) x = 0.0f; cutoffR = 0.0f; }
};

class ModMatrix
{
public:
    ModSlot slots[kNumModSlots];
    int numActive = 0;
    int active[kNumModSlots] {};

    /** Rebuild the list of live slots (once per block). */
    void refresh() noexcept
    {
        numActive = 0;
        for (int i = 0; i < kNumModSlots; ++i)
            if (slots[i].enabled && slots[i].src != SrcNone && slots[i].dst != DstNone && slots[i].amount != 0.0f)
                active[numActive++] = i;
    }

    bool hasDest (int d) const noexcept
    {
        for (int k = 0; k < numActive; ++k) if (slots[active[k]].dst == d) return true;
        return false;
    }

    /** src / srcR: source values for left channel and right channel (srcR differs for LFOs only). */
    void evaluate (const float* src, const float* srcR, ModOutputs& out, bool globalOnly) const noexcept
    {
        out.clear();
        for (int k = 0; k < numActive; ++k)
        {
            const ModSlot& s = slots[active[k]];
            if (globalOnly != (s.dst >= kFirstGlobalDest)) continue;
            out.d[s.dst] += shape (src[s.src], s) * s.amount;
            if (s.dst == DstCutoff) out.cutoffR += shape (srcR[s.src], s) * s.amount;
        }
        if (! globalOnly) out.cutoffR -= out.d[DstCutoff]; // stored as a delta relative to left
    }

    static inline float shape (float v, const ModSlot& s) noexcept
    {
        const bool bi = sourceIsBipolar (s.src);
        if (s.unipolar) { if (bi) v = 0.5f * (v + 1.0f); }
        else { if (! bi) v = 2.0f * v - 1.0f; }
        return applyCurve (clamp (v, -1.0f, 1.0f), s.curve);
    }
};
} // namespace vox
