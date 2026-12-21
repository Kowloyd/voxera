#include "FXChain.h"
#include <cstring>

namespace vox
{
void FXChain::prepare (float sampleRate, int block)
{
    sr = sampleRate; maxBlock = std::max (16, block);
    reverb.prepare (sr); delay.prepare (sr); tape.prepare (sr); chorus.prepare (sr); flanger.prepare (sr);
    phaser.prepare (sr); saturation.prepare (sr); distortion.prepare (sr); crusher.prepare (sr); stutter.prepare (sr);
    glitch.prepare (sr); drift.prepare (sr); widener.prepare (sr); eq.prepare (sr); comp.prepare (sr); granular.prepare (sr);
    for (auto* v : { &inL, &inR, &tmpL, &tmpR, &accL, &accR }) v->assign ((size_t) maxBlock, 0.0f);
}

void FXChain::reset()
{
    reverb.reset(); delay.reset(); tape.reset(); chorus.reset(); flanger.reset(); phaser.reset(); saturation.reset();
    distortion.reset(); crusher.reset(); stutter.reset(); glitch.reset(); drift.reset(); widener.reset(); eq.reset();
    comp.reset(); granular.reset();
}

void FXChain::update (const float* p, const Transport& tr, const GlobalMods& gm)
{
    const double bpm = tr.bpm > 1.0 ? tr.bpm : 120.0;
    auto B = [&] (int i) { return p[i] > 0.5f; };
    auto I = [&] (int i) { return (int) std::lround (p[i]); };

    enabled[FxReverb] = B (RvbOn);     enabled[FxDelay] = B (DlyOn);       enabled[FxTape] = B (TdlOn);
    enabled[FxChorus] = B (ChoOn);     enabled[FxFlanger] = B (FlaOn);     enabled[FxPhaser] = B (PhaOn);
    enabled[FxSaturation] = B (SatOn); enabled[FxDistortion] = B (DstOn);  enabled[FxCrusher] = B (CrsOn);
    enabled[FxStutter] = B (StuOn);    enabled[FxGlitch] = B (GliOn);      enabled[FxDrift] = B (DrfOn);
    enabled[FxWidener] = B (WidOn);    enabled[FxEq] = B (EqOn);           enabled[FxCompressor] = B (CmpOn);
    enabled[FxGranular] = B (GrnOn);
    parallel = I (FxRoute) == 1;

    // routing order (duplicates are ignored; effects not referenced by any slot are appended)
    bool used[kNumFx] {};
    orderCount = 0;
    for (int s = 0; s < kNumFx; ++s)
    {
        const int id = clamp (I (FxSlot1 + s), 0, kNumFx - 1);
        if (! used[id]) { used[id] = true; order[orderCount++] = id; }
    }
    for (int id = 0; id < kNumFx; ++id) if (! used[id]) order[orderCount++] = id;

    sReverb = { I (RvbType), clamp (p[RvbMix] + gm.reverbMix, 0.0f, 1.0f), p[RvbSize], p[RvbDecay], p[RvbDamp], p[RvbPre], p[RvbWidth] };

    float dlyMs = B (DlySync) ? (float) (divisionToBeats (I (DlyDiv)) * 60000.0 / bpm) : p[DlyTime];
    dlyMs *= std::exp2 (gm.delayTime);
    sDelay = { p[DlyMix], clamp (dlyMs, 1.0f, 4000.0f), clamp (p[DlyFb] + gm.delayFb * 0.5f, 0.0f, 0.98f), p[DlyTone], p[DlySpread], B (DlyPP) };
    sTape = { p[TdlMix], p[TdlTime], p[TdlFb], p[TdlWow], p[TdlFlutter], p[TdlSat], p[TdlTone] };
    sChorus = { p[ChoMix], p[ChoRate], clamp (p[ChoDepth] + gm.chorusDepth, 0.0f, 1.0f), p[ChoWidth], I (ChoVoices) };
    sFlanger = { p[FlaMix], p[FlaRate], p[FlaDepth], p[FlaFb], p[FlaManual] };
    static const int stages[4] = { 4, 6, 8, 12 };
    sPhaser = { p[PhaMix], p[PhaRate], p[PhaDepth], p[PhaFb], stages[clamp (I (PhaStages), 0, 3)] };
    sSat = { p[SatMix], clamp (p[SatDrive] + gm.distDrive, 0.0f, 1.0f), p[SatTone], p[SatBias] };
    sDist = { p[DstMix], clamp (p[DstDrive] + gm.distDrive, 0.0f, 1.0f), p[DstTone], p[DstOut], I (DstType) };
    sCrush = { p[CrsMix], clamp (p[CrsBits] - gm.crush * 10.0f, 2.0f, 16.0f), clamp (p[CrsRate] * std::exp2 (gm.crush * 3.0f), 1.0f, 60.0f), p[CrsJitter] };
    sStutter = { clamp (p[StuMix] + gm.stutterMix, 0.0f, 1.0f), I (StuDiv), I (StuRepeats), p[StuGate], I (StuRetrig), p[StuRandom],
                 p[StuSize], B (StuReverse), p[StuPitch], p[StuGrain], I (StuPattern) };
    sGlitch = { p[GliMix], I (GliDiv), p[GliChance], p[GliReverse], p[GliPitch], p[GliStop] };
    sDrift = { p[DrfMix], p[DrfDepth], p[DrfRate], p[DrfNoise] };
    sWiden = { p[WidWidth], p[WidHaas], p[WidMonoLo] };
    sEq = { p[EqLowG], p[EqLowF], p[EqMidG], p[EqMidF], p[EqMidQ], p[EqHighG], p[EqHighF], p[EqLoCut], p[EqHiCut] };
    sComp = { p[CmpMix], p[CmpThresh], p[CmpRatio], p[CmpAttack], p[CmpRelease], p[CmpMakeup], p[CmpKnee] };
    sGran = { p[GrnMix], p[GrnSize], p[GrnDens], p[GrnPitch], p[GrnSpray], p[GrnFb], B (GrnFreeze) };
}

void FXChain::runEffect (int id, float* L, float* R, int n, const Transport& tr) noexcept
{
    switch (id)
    {
        case FxReverb:     reverb.process (L, R, n, sReverb); break;
        case FxDelay:      delay.process (L, R, n, sDelay); break;
        case FxTape:       tape.process (L, R, n, sTape); break;
        case FxChorus:     chorus.process (L, R, n, sChorus); break;
        case FxFlanger:    flanger.process (L, R, n, sFlanger); break;
        case FxPhaser:     phaser.process (L, R, n, sPhaser); break;
        case FxSaturation: saturation.process (L, R, n, sSat); break;
        case FxDistortion: distortion.process (L, R, n, sDist); break;
        case FxCrusher:    crusher.process (L, R, n, sCrush); break;
        case FxStutter:    stutter.process (L, R, n, sStutter, tr); break;
        case FxGlitch:     glitch.process (L, R, n, sGlitch, tr); break;
        case FxDrift:      drift.process (L, R, n, sDrift); break;
        case FxWidener:    widener.process (L, R, n, sWiden); break;
        case FxEq:         eq.process (L, R, n, sEq); break;
        case FxCompressor: comp.process (L, R, n, sComp); break;
        case FxGranular:   granular.process (L, R, n, sGran); break;
        default: break;
    }
}

void FXChain::process (float* L, float* R, int n, const Transport& tr) noexcept
{
    for (int off = 0; off < n; off += maxBlock)
    {
        const int m = std::min (maxBlock, n - off);
        float* l = L + off; float* r = R + off;
        if (! parallel)
        {
            for (int k = 0; k < orderCount; ++k) if (enabled[order[k]]) runEffect (order[k], l, r, m, tr);
            continue;
        }
        // parallel: out = in + Σ (fx(in) - in); dynamics/tone utilities (EQ, comp, widener) stay serial at the end
        std::memcpy (inL.data(), l, sizeof (float) * (size_t) m);
        std::memcpy (inR.data(), r, sizeof (float) * (size_t) m);
        std::memcpy (accL.data(), l, sizeof (float) * (size_t) m);
        std::memcpy (accR.data(), r, sizeof (float) * (size_t) m);
        for (int k = 0; k < orderCount; ++k)
        {
            const int id = order[k];
            if (! enabled[id] || id == FxEq || id == FxCompressor || id == FxWidener) continue;
            std::memcpy (tmpL.data(), inL.data(), sizeof (float) * (size_t) m);
            std::memcpy (tmpR.data(), inR.data(), sizeof (float) * (size_t) m);
            runEffect (id, tmpL.data(), tmpR.data(), m, tr);
            for (int i = 0; i < m; ++i) { accL[(size_t) i] += tmpL[(size_t) i] - inL[(size_t) i]; accR[(size_t) i] += tmpR[(size_t) i] - inR[(size_t) i]; }
        }
        std::memcpy (l, accL.data(), sizeof (float) * (size_t) m);
        std::memcpy (r, accR.data(), sizeof (float) * (size_t) m);
        for (int k = 0; k < orderCount; ++k)
        {
            const int id = order[k];
            if (enabled[id] && (id == FxEq || id == FxCompressor || id == FxWidener)) runEffect (id, l, r, m, tr);
        }
    }
}
} // namespace vox
