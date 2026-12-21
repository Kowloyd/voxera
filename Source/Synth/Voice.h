// VOXERA – one polyphonic voice: three engines, per-engine filters and envelopes, LFOs, mod matrix
#pragma once
#include "../Engines/AnalogEngine/AnalogVoice.h"
#include "../Engines/VocalSampleEngine/SampleVoice.h"
#include "../Engines/FormantEngine/FormantVoice.h"
#include "../Filters/Filters.h"
#include "../DSP/Envelope.h"
#include "../Modulation/LFO.h"
#include "../Modulation/ModMatrix.h"

namespace vox
{
constexpr int kControlRate = 32;  // samples per modulation update
constexpr int kNumEngines = 3;

struct EngineCommon
{
    bool on = true;
    float volGain = 0.5f, pan = 0, width = 1, tuneSt = 0, velSens = 0.6f;
    float a = 0.01f, d = 0.4f, s = 0.8f, r = 0.4f;
    int route = 0;
    float send = 1;
    FilterType ftype = FilterType::LP24;
    float cutoff = 8000, reso = 0.15f, drive = 0, keyTrk = 0.3f, envAmt = 0.2f, velAmt = 0, fmix = 1, fstereo = 0, fmorph = 0;
};

/** Everything a voice needs for one block, resolved once by the synth. */
struct BlockSettings
{
    float sampleRate = 48000.0f;
    EngineCommon eng[kNumEngines];
    AnalogSettings analog;
    SampleSettings sampler;
    FormantSettings formant;
    LfoSettings lfo[kNumLfos];
    float envA[3], envD[3], envS[3], envR[3];
    float glideSec = 0;
    float spread = 0.3f;
    ModMatrix matrix;
};

/** Values shared by all voices (global sources). */
struct GlobalSources
{
    float aftertouch = 0, modWheel = 0, pitchBend = 0, expression = 1, envFollow = 0, stepSeq = 0, timbre = 0;
    float macro1 = 0, macro2 = 0;
    float bendSemis = 0;      // pitch bend in semitones (non-MPE)
    float globalLfoPhase[kNumLfos] {};
};

class Voice
{
public:
    void prepare (float sr)
    {
        for (auto& e : filt) for (auto& f : e) f.prepare (sr);
        for (auto& e : amp) e.setSampleRate (sr);
        for (auto& e : modEnv) e.setSampleRate (sr);
    }

    // ---------------------------------------------------------------- note control
    void start (int noteNum, float vel, int chan, const BlockSettings& bs, const GlobalSources& gs, const SampleSet* setA,
                const SampleSet* setB, unsigned rr, uint64_t age, float glideFromNote, bool legato, float stackDetuneSt,
                float stackPan, uint32_t seed, int voiceIndex)
    {
        const bool wasSounding = wasActiveBefore();
        note = noteNum; velocity = vel; channel = chan; noteAge = age;
        keyDown = true; sustained = false; active = true; stealing = false;
        targetPitch = (float) noteNum;
        if (! legato || ! wasSounding) currentPitch = glideFromNote >= 0 && bs.glideSec > 0 ? glideFromNote : (float) noteNum;
        stackDet = stackDetuneSt; stackPanOffset = stackPan;
        voicePan = ((voiceIndex & 1) ? 1.0f : -1.0f) * (0.25f + 0.75f * (float) ((voiceIndex * 7) % 5) / 4.0f);
        rng.seed (seed);
        noteRandom = rng.bi();
        if (! legato)
        {
            mpeBend = 0; mpePressure = 0; mpeTimbre = 0.5f; polyAT = 0;
            for (int e = 0; e < kNumEngines; ++e)
            {
                amp[e].setParameters (bs.eng[e].a, bs.eng[e].d, bs.eng[e].s, bs.eng[e].r);
                amp[e].noteOn (false);
                for (auto& f : filt[e]) f.reset();
            }
            for (int m = 0; m < 3; ++m) { modEnv[m].setParameters (bs.envA[m], bs.envD[m], bs.envS[m], bs.envR[m]); modEnv[m].noteOn (false); }
            for (int l = 0; l < kNumLfos; ++l) { lfo[l].setSeed (seed + (uint32_t) l * 131u); lfo[l].noteOn (bs.lfo[l], gs.globalLfoPhase[l]); }
            analogV.start (seed ^ 0x1111u, true);
            sampleV.start (setA, setB, noteNum, (int) (vel * 127.0f), rr, bs.sampler, seed ^ 0x2222u);
            formantV.start (seed ^ 0x3333u);
            controlCountdown = 0;
            firstControl = true;
        }
        else
        {
            // legato: keep envelopes, move pitch
            for (int e = 0; e < kNumEngines; ++e) amp[e].noteOn (true);
        }
    }

    void release() noexcept
    {
        keyDown = false;
        for (auto& e : amp) e.noteOff();
        for (auto& e : modEnv) e.noteOff();
    }
    void kill() noexcept { stealing = true; for (auto& e : amp) e.kill(); }
    void hardStop() noexcept { active = false; sampleV.stop(); for (auto& e : amp) e.resetHard(); }

    bool isActive() const noexcept { return active; }
    bool isKeyDown() const noexcept { return keyDown; }
    bool isReleasing() const noexcept { return ! keyDown; }
    bool isStealing() const noexcept { return stealing; }
    float level() const noexcept { float m = 0; for (auto& e : amp) m = std::max (m, e.getLevel()); return m; }

    // ---------------------------------------------------------------- rendering
    /** Render n samples (n <= block) into the three engine buses (L/R each). */
    void render (float* const* busL, float* const* busR, int n, const BlockSettings& bs, const GlobalSources& gs,
                 float pitchBendSemis) noexcept
    {
        if (! active) return;
        const float sr = bs.sampleRate;
        int done = 0;
        while (done < n)
        {
            if (controlCountdown <= 0)
            {
                updateControl (bs, gs, pitchBendSemis);
                controlCountdown = kControlRate;
                if (firstControl) { for (int e = 0; e < kNumEngines; ++e) engineGainPrev[e] = engineGain[e]; firstControl = false; }
            }
            const int m = std::min (n - done, controlCountdown);
            renderChunk (busL, busR, done, m, bs, sr);
            done += m;
            controlCountdown -= m;
        }

        bool anyEnv = false;
        for (int e = 0; e < kNumEngines; ++e) if (bs.eng[e].on && amp[e].isActive()) anyEnv = true;
        if (! anyEnv) { active = false; sampleV.stop(); }
    }

    // sources visible to the global (per-block) modulation context
    float srcValues[NumModSources] {}, srcValuesR[NumModSources] {};
    int note = 60, channel = 1;
    float velocity = 0.8f;
    uint64_t noteAge = 0;
    bool sustained = false;
    float mpeBend = 0, mpePressure = 0, mpeTimbre = 0.5f, polyAT = 0;

private:
    bool wasActiveBefore() const noexcept { return active && level() > 0.0f; }

    void updateControl (const BlockSettings& bs, const GlobalSources& gs, float bendSemis) noexcept
    {
        const float sr = bs.sampleRate;
        // ---- modulators
        for (int l = 0; l < kNumLfos; ++l) lfo[l].advance (bs.lfo[l], kControlRate, sr);
        float envLv[3];
        for (int m = 0; m < 3; ++m)
        {
            modEnv[m].setParameters (bs.envA[m], bs.envD[m], bs.envS[m], bs.envR[m]);
            envLv[m] = modEnv[m].advance (kControlRate);
        }

        float* s = srcValues;
        s[SrcNone] = 0;
        for (int l = 0; l < kNumLfos; ++l) s[SrcLfo1 + l] = lfo[l].valueL;
        s[SrcEnv1] = envLv[0]; s[SrcEnv2] = envLv[1]; s[SrcEnv3] = envLv[2];
        s[SrcVelocity] = velocity;
        s[SrcAftertouch] = std::max (gs.aftertouch, mpePressure);
        s[SrcPolyAT] = std::max (polyAT, mpePressure);
        s[SrcModWheel] = gs.modWheel;
        s[SrcPitchBend] = gs.pitchBend;
        s[SrcExpression] = gs.expression;
        s[SrcRandom] = noteRandom;
        s[SrcKeyTrack] = ((float) note - 60.0f) / 60.0f;
        s[SrcEnvFollow] = gs.envFollow;
        s[SrcStepSeq] = gs.stepSeq;
        s[SrcMpeTimbre] = std::max (gs.timbre, mpeTimbre == 0.5f ? 0.0f : mpeTimbre);
        s[SrcMacro1] = gs.macro1; s[SrcMacro2] = gs.macro2;
        for (int i = 0; i < NumModSources; ++i) srcValuesR[i] = s[i];
        for (int l = 0; l < kNumLfos; ++l) srcValuesR[SrcLfo1 + l] = lfo[l].valueR;
        bs.matrix.evaluate (srcValues, srcValuesR, mods, false);

        // ---- glide
        if (bs.glideSec > 0.0005f && currentPitch != targetPitch)
        {
            const float stepSt = (float) kControlRate / (bs.glideSec * sr) * 12.0f; // ≈ one octave per glide time
            if (currentPitch < targetPitch) currentPitch = std::min (targetPitch, currentPitch + std::max (stepSt, (targetPitch - currentPitch) * 0.02f));
            else currentPitch = std::max (targetPitch, currentPitch - std::max (stepSt, (currentPitch - targetPitch) * 0.02f));
        }
        else currentPitch = targetPitch;

        const float pitch = currentPitch + bendSemis + mpeBend + stackDet + mods.d[DstPitch] * 24.0f;

        // ---- engine settings for this chunk
        for (int e = 0; e < kNumEngines; ++e)
        {
            const EngineCommon& ec = bs.eng[e];
            amp[e].setParameters (ec.a, ec.d, ec.s, ec.r);
            enginePitch[e] = pitch + ec.tuneSt;
            const float velG = 1.0f - ec.velSens + ec.velSens * std::pow (velocity, 1.3f);
            float vm = 1.0f + mods.d[DstVolume] + mods.d[DstE1Vol + e];
            engineGain[e] = ec.volGain * velG * clamp (vm, 0.0f, 2.0f);
            float pan = clamp (ec.pan + mods.d[DstPan] + voicePan * bs.spread * 0.6f + stackPanOffset, -1.0f, 1.0f);
            panL[e] = std::cos ((pan + 1.0f) * kPi * 0.25f) * 1.41421356f;
            panR[e] = std::sin ((pan + 1.0f) * kPi * 0.25f) * 1.41421356f;
            widthE[e] = clamp (ec.width + mods.d[DstWidth], 0.0f, 2.0f);

            // filter (Use Filter 1 routing borrows engine-1 settings)
            const EngineCommon& fc = ec.route == 2 ? bs.eng[0] : ec;
            filterActive[e] = ec.route != 1;
            if (filterActive[e])
            {
                const float oct = fc.keyTrk * ((float) note - 60.0f) / 12.0f + fc.envAmt * envLv[0] * 6.0f
                                  + fc.velAmt * velocity * 4.0f + mods.d[DstCutoff] * 6.0f;
                const float cut = clamp (fc.cutoff * std::exp2 (oct), 20.0f, 20000.0f);
                const float cutR = clamp (cut * std::exp2 (fc.fstereo + mods.cutoffR * 6.0f), 20.0f, 20000.0f);
                const float res = clamp (fc.reso + mods.d[DstResonance], 0.0f, 1.0f);
                const float drv = clamp (fc.drive + mods.d[DstDriveFilter], 0.0f, 1.0f);
                const float hz = midiToHz (enginePitch[e]);
                filt[e][0].setType (fc.ftype); filt[e][1].setType (fc.ftype);
                filt[e][0].update (cut, res, drv, fc.fmorph, hz, sr);
                filt[e][1].update (cutR, res, drv, fc.fmorph, hz, sr);
                filterMix[e] = fc.fmix;
            }
        }
    }

    void renderChunk (float* const* busL, float* const* busR, int offset, int m, const BlockSettings& bs, float sr) noexcept
    {
        for (int e = 0; e < kNumEngines; ++e)
        {
            const EngineCommon& ec = bs.eng[e];
            if (! ec.on) continue;
            if (! amp[e].isActive()) continue;
            float tl[kControlRate], tr[kControlRate];
            for (int i = 0; i < m; ++i) tl[i] = tr[i] = 0.0f;

            switch (e)
            {
                case 0:
                {
                    AnalogMods am;
                    am.pitchSt = enginePitch[0];
                    am.osc1St = mods.d[DstOsc1Pitch] * 24.0f;
                    am.osc2St = mods.d[DstOsc2Pitch] * 24.0f;
                    am.pwMod = mods.d[DstPulseWidth] * 0.45f;
                    am.mixMod = mods.d[DstOscMix];
                    analogV.render (tl, tr, m, bs.analog, am, sr);
                    break;
                }
                case 1:
                {
                    SampleMods sm;
                    sm.noteSt = enginePitch[1];
                    sm.posMod = mods.d[DstSamplePos];
                    sm.pitchMod = mods.d[DstSamplePitch] * 24.0f;
                    sm.densityMod = mods.d[DstGrainDensity];
                    sm.sizeMod = mods.d[DstGrainSize];
                    sm.formantMod = mods.d[DstFormantFreq] * 12.0f;
                    sampleV.render (tl, tr, m, bs.sampler, sm, sr);
                    break;
                }
                default:
                {
                    FormantMods fm;
                    fm.noteSt = enginePitch[2];
                    fm.shiftSt = mods.d[DstFormantFreq] * 12.0f;
                    fm.x = mods.d[DstFormantX];
                    fm.y = mods.d[DstFormantY];
                    fm.breath = mods.d[DstBreath];
                    formantV.render (tl, tr, m, bs.formant, fm, sr);
                    break;
                }
            }

            const float g0 = engineGainPrev[e], g1 = engineGain[e];
            const float gStep = (g1 - g0) / (float) std::max (1, m);
            engineGainPrev[e] = g1;
            const float w = widthE[e];
            float* bl = busL[e] + offset;
            float* br = busR[e] + offset;
            for (int i = 0; i < m; ++i)
            {
                float l = tl[i], r = tr[i];
                if (filterActive[e])
                {
                    const float fl = filt[e][0].process (l), fr = filt[e][1].process (r);
                    l = lerp (l, fl, filterMix[e]); r = lerp (r, fr, filterMix[e]);
                }
                const float env = amp[e].tick();
                const float g = g0 + gStep * (float) (i + 1);
                const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * w;
                l = (mid + side) * env * g; r = (mid - side) * env * g;
                bl[i] += l * panL[e];
                br[i] += r * panR[e];
            }
        }
    }

    AnalogVoice analogV;
    SampleVoice sampleV;
    FormantVoice formantV;
    MultiFilter filt[kNumEngines][2];
    ADSR amp[kNumEngines], modEnv[3];
    Lfo lfo[kNumLfos];
    ModOutputs mods;
    Rng rng;

    bool active = false, keyDown = false, stealing = false;
    float currentPitch = 60, targetPitch = 60, stackDet = 0, stackPanOffset = 0, voicePan = 0, noteRandom = 0;
    float enginePitch[kNumEngines] {}, engineGain[kNumEngines] {}, engineGainPrev[kNumEngines] {}, panL[kNumEngines] {}, panR[kNumEngines] {};
    float widthE[kNumEngines] {}, filterMix[kNumEngines] {};
    bool filterActive[kNumEngines] {};
    int controlCountdown = 0;
    bool firstControl = true;

public:
    void setTargetPitch (float p) noexcept { targetPitch = p; }
    float getCurrentPitch() const noexcept { return currentPitch; }
};
} // namespace vox
