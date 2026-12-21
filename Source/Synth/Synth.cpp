#include "Synth.h"
#include <cstring>

namespace vox
{
Synth::Synth() { loadDefaults(); }

// voices hold references into the sample sets owned by the slots: stop them first
Synth::~Synth() { for (auto& v : voices) v.hardStop(); }

void Synth::loadDefaults() noexcept
{
    for (int i = 0; i < NumParams; ++i) own[i].store (paramDef (i).defV);
}

void Synth::prepare (double sr, int maxHostBlock)
{
    sampleRate = sr;
    maxBlock = std::max (kInternalBlock, maxHostBlock);
    for (auto& v : voices) v.prepare ((float) sr);
    for (auto& e : bus) for (auto& c : e) c.assign ((size_t) kInternalBlock, 0.0f);
    for (auto* b : { &dryL, &dryR, &fxL, &fxR }) b->assign ((size_t) kInternalBlock, 0.0f);
    fx.prepare ((float) sr, kInternalBlock);
    for (auto& f : masterFilt) f.prepare ((float) sr);
    masterGain.setRampLength ((int) (sr * 0.02));
    merged.reserve (2048); arpEvents.resize (512); chunkEvents.reserve (2048);
    for (int l = 0; l < kNumLfos; ++l) globalLfo[l].setSeed (0xBEEF + (uint32_t) l);
    reset();
}

void Synth::reset()
{
    for (auto& v : voices) v.hardStop();
    fx.reset();
    for (auto& f : masterFilt) f.reset();
    arp.reset(); seq.reset();
    monoCount = 0; sustainDown = false; envFollow = 0;
    snapshotParams();
    masterGain.reset (dbToGain (pv[MasterVol]));
}

void Synth::snapshotParams() noexcept
{
    if (extParams) for (int i = 0; i < NumParams; ++i) pv[i] = extParams[i]->load (std::memory_order_relaxed);
    else for (int i = 0; i < NumParams; ++i) pv[i] = own[i].load (std::memory_order_relaxed);
}

void Synth::buildSettings (const Transport& tr) noexcept
{
    const float* p = pv;
    auto B = [&] (int i) { return p[i] > 0.5f; };
    auto I = [&] (int i) { return (int) std::lround (p[i]); };
    const double bpm = tr.bpm > 1.0 ? tr.bpm : 120.0;

    bs.sampleRate = (float) sampleRate;
    const bool ampLink = B (AmpLink);
    for (int e = 0; e < kNumEngines; ++e)
    {
        EngineCommon& ec = bs.eng[e];
        auto E = [&] (int base) { return p[engineParam (e, base)]; };
        ec.on = E (E1_On) > 0.5f;
        ec.volGain = dbToGain (E (E1_Vol));
        ec.pan = E (E1_Pan); ec.width = E (E1_Width);
        ec.tuneSt = 12.0f * std::round (E (E1_Oct)) + std::round (E (E1_Semi)) + E (E1_Fine) * 0.01f;
        ec.velSens = E (E1_VelSens);
        ec.a = ampLink ? p[AmpA] : E (E1_A); ec.d = ampLink ? p[AmpD] : E (E1_D);
        ec.s = ampLink ? p[AmpS] : E (E1_S); ec.r = ampLink ? p[AmpR] : E (E1_R);
        ec.route = (int) std::lround (E (E1_Route));
        ec.send = E (E1_Send);
        ec.ftype = (FilterType) clamp ((int) std::lround (E (E1_FType)), 0, 9);
        ec.cutoff = E (E1_Cutoff); ec.reso = E (E1_Reso); ec.drive = E (E1_Drive); ec.keyTrk = E (E1_KeyTrk);
        ec.envAmt = E (E1_EnvAmt); ec.velAmt = E (E1_VelAmt); ec.fmix = E (E1_FMix); ec.fstereo = E (E1_FStereo);
        ec.fmorph = E (E1_FMorph);
    }
    // macro "Ooze" thickens: drift, unison detune and formant movement
    const float ooze = p[Macro1];
    AnalogSettings& a = bs.analog;
    a.w1 = (Wave) clamp (I (Osc1Wave), 0, 5); a.shape1 = p[Osc1Shape]; a.pw1 = p[Osc1PW]; a.sync = B (Osc1Sync); a.l1 = p[Osc1Level];
    a.w2 = (Wave) clamp (I (Osc2Wave), 0, 3); a.osc2Semi = (float) I (Osc2Semi); a.osc2Fine = p[Osc2Fine]; a.osc2Fm = p[Osc2FM]; a.l2 = p[Osc2Level];
    a.w3 = (Wave) clamp (I (Osc3Wave), 0, 3); a.osc3Oct = (float) I (Osc3Oct); a.osc3Detune = p[Osc3Detune]; a.l3 = p[Osc3Level];
    a.subLevel = p[SubLevel]; a.subOct = I (SubOct); a.noiseLevel = p[NoiseLevel]; a.pinkNoise = I (NoiseType) == 1;
    a.unison = I (UniVoices); a.uniDetune = clamp (p[UniDetune] + ooze * 0.3f, 0.0f, 1.0f); a.uniSpread = p[UniSpread];
    a.drift = clamp (p[Drift] + ooze * 0.6f, 0.0f, 1.0f); a.ring = p[RingMod]; a.phaseMod = p[PhaseMod]; a.crossMod = p[CrossMod];

    SampleSettings& s = bs.sampler;
    s.mode = (SampleMode) clamp (I (SmpMode), 0, 2);
    s.start = p[SmpStart]; s.end = p[SmpEnd]; s.loop = B (SmpLoop); s.loopStart = p[SmpLoopS]; s.loopEnd = p[SmpLoopE];
    s.xfade = p[SmpXfade]; s.reverse = B (SmpReverse); s.pitchSt = p[SmpPitch]; s.formantSt = p[SmpFormant]; s.roundRobin = B (SmpRR);
    s.grainPos = p[GrainPos]; s.scanSpeed = p[GrainSpeed]; s.grainSizeMs = p[GrainSize]; s.density = p[GrainDens];
    s.texture = p[GrainTex]; s.random = clamp (p[GrainRand] + ooze * 0.2f, 0.0f, 1.0f); s.blend = p[SmpBlend];

    FormantSettings& f = bs.formant;
    f.x = p[FmX]; f.y = p[FmY]; f.shiftSt = p[FmShift]; f.bwMul = p[FmBw]; f.intensity = p[FmIntensity];
    f.move = clamp (p[FmMove] + ooze * 0.4f, 0.0f, 1.0f); f.moveRate = p[FmMoveRate]; f.character = p[FmChar]; f.breath = p[FmBreath];
    f.reso = p[FmReso]; f.bright = p[FmBright]; f.source = I (FmSource); f.noise = p[FmNoise]; f.vib = p[FmVib];
    f.vibRate = p[FmVibRate]; f.ensemble = p[FmEnsemble];

    for (int l = 0; l < kNumLfos; ++l)
    {
        LfoSettings& ls = bs.lfo[l];
        auto Lp = [&] (int base) { return p[lfoParam (l, base)]; };
        ls.wave = (LfoWave) clamp ((int) std::lround (Lp (Lfo1_Wave)), 0, 7);
        const bool sync = Lp (Lfo1_Sync) > 0.5f;
        const double beats = divisionToBeats ((int) std::lround (Lp (Lfo1_Div)));
        ls.rateHz = sync ? (float) (bpm / 60.0 / beats) : Lp (Lfo1_Rate);
        if (l == 1) ls.rateHz *= std::exp2 (p[Macro2] * 2.0f); // macro "Motion" speeds up LFO 2
        ls.phaseOffset = Lp (Lfo1_Phase); ls.fadeSec = Lp (Lfo1_Fade);
        ls.retrig = Lp (Lfo1_Retrig) > 0.5f; ls.oneShot = Lp (Lfo1_OneShot) > 0.5f; ls.stereo = Lp (Lfo1_Stereo);
        for (int k = 0; k < kLfoCustomSteps; ++k) ls.steps[k] = Lp (Lfo1_S1 + k);
    }
    for (int m = 0; m < 3; ++m)
    {
        bs.envA[m] = p[envParam (m, Env1_A)]; bs.envD[m] = p[envParam (m, Env1_D)];
        bs.envS[m] = p[envParam (m, Env1_S)]; bs.envR[m] = p[envParam (m, Env1_R)];
    }
    bs.glideSec = p[Glide];
    bs.spread = p[Spread];
    for (int k = 0; k < kNumModSlots; ++k)
    {
        ModSlot& ms = bs.matrix.slots[k];
        ms.src = clamp ((int) std::lround (p[modParam (k, Mod1_Src)]), 0, NumModSources - 1);
        ms.dst = clamp ((int) std::lround (p[modParam (k, Mod1_Dst)]), 0, NumModDests - 1);
        ms.amount = p[modParam (k, Mod1_Amt)];
        ms.unipolar = p[modParam (k, Mod1_Pol)] > 0.5f;
        ms.curve = (int) std::lround (p[modParam (k, Mod1_Curve)]);
        ms.enabled = p[modParam (k, Mod1_On)] > 0.5f;
    }
    bs.matrix.refresh();

    playMode = I (PlayMode);
    polyphony = clamp (I (Polyphony), 1, kMaxPolyphony);
    bendRange = (float) I (BendRange);
    mpe = B (MpeOn);
    mpeRange = (float) I (MpeRange);

    seqSettings.run = B (SeqOn); seqSettings.div = I (SeqDiv); seqSettings.length = I (SeqLen);
    seqSettings.swing = p[SeqSwing]; seqSettings.smooth = p[SeqSmooth];
    for (int k = 0; k < kNumSeqSteps; ++k)
    {
        seqSettings.value[k] = p[seqParam (k, Seq_V1)];
        seqSettings.prob[k] = p[seqParam (k, Seq_P1)];
        seqSettings.ratchet[k] = (int) std::lround (p[seqParam (k, Seq_R1)]);
    }
    arpSettings.mode = I (ArpMode); arpSettings.sync = B (ArpSync); arpSettings.div = I (ArpDiv);
    arpSettings.rateHz = p[ArpRateHz]; arpSettings.gate = p[ArpGate]; arpSettings.swing = p[ArpSwing];
    arpSettings.octaves = I (ArpOct); arpSettings.velMode = I (ArpVelMode); arpSettings.fixedVel = I (ArpVel);
    arpSettings.hold = B (ArpHold); arpSettings.retrig = B (ArpRetrig);
}

// ------------------------------------------------------------------------------------------ voices
Voice* Synth::allocateVoice() noexcept
{
    int live = 0;
    for (auto& v : voices) if (v.isActive() && ! v.isStealing()) ++live;
    if (live >= polyphony)
    {
        // steal: quietest releasing voice first, otherwise the oldest held voice
        Voice* victim = nullptr;
        float best = 1.0e9f;
        for (auto& v : voices)
            if (v.isActive() && ! v.isStealing() && v.isReleasing() && v.level() < best) { best = v.level(); victim = &v; }
        if (victim == nullptr)
        {
            uint64_t oldest = ~0ull;
            for (auto& v : voices)
                if (v.isActive() && ! v.isStealing() && v.noteAge < oldest) { oldest = v.noteAge; victim = &v; }
        }
        if (victim) victim->kill();
    }
    for (auto& v : voices) if (! v.isActive()) return &v;
    // pool exhausted: hard-steal the quietest fading voice
    Voice* q = &voices[0];
    for (auto& v : voices) if (v.level() < q->level()) q = &v;
    q->hardStop();
    return q;
}

void Synth::startVoice (Voice* v, int note, float vel, int ch, bool legato, float stackDet, float stackPan) noexcept
{
    const int idx = (int) (v - voices);
    const bool glideAllowed = (int) std::lround (pv[GlideMode]) == 0 || monoCount > 1 || legato;
    const float from = glideAllowed ? lastPlayedPitch : -1.0f;
    v->start (note, vel, ch, bs, gs, curSetA, curSetB, rrCounter, ++ageCounter, from, legato, stackDet, stackPan,
              seedCounter = seedCounter * 1664525u + 1013904223u, idx);
    if (mpe && ch >= 2 && ch <= 16)
    {
        v->mpeBend = chanBend[ch] * mpeRange; v->mpePressure = chanPressure[ch]; v->mpeTimbre = chanTimbre[ch];
    }
}

void Synth::noteOn (int note, float vel, int ch) noexcept
{
    lastNote.store (note);
    ++rrCounter;
    if (playMode == 1 || playMode == 2) // mono / legato
    {
        // push to note stack
        for (int i = 0; i < monoCount; ++i) if (monoStack[i] == note) { for (int k = i; k < monoCount - 1; ++k) { monoStack[k] = monoStack[k + 1]; monoVel[k] = monoVel[k + 1]; } --monoCount; break; }
        if (monoCount < 16) { monoStack[monoCount] = note; monoVel[monoCount] = vel; ++monoCount; }
        Voice* cur = nullptr;
        for (auto& v : voices) if (v.isActive() && ! v.isStealing()) { cur = &v; break; }
        const bool legato = playMode == 2 && cur != nullptr && monoCount > 1;
        if (cur != nullptr && (legato || playMode == 1))
        {
            if (legato) { cur->setTargetPitch ((float) note); cur->note = note; startVoice (cur, note, vel, ch, true, 0, 0); }
            else { cur->kill(); Voice* v = allocateVoice(); startVoice (v, note, vel, ch, false, 0, 0); }
        }
        else
        {
            for (auto& v : voices) if (v.isActive() && ! v.isStealing()) v.kill();
            Voice* v = allocateVoice();
            startVoice (v, note, vel, ch, false, 0, 0);
        }
        lastPlayedPitch = (float) note;
        return;
    }

    // retrigger of the same key releases the previous instance
    for (auto& v : voices) if (v.isActive() && v.note == note && v.channel == ch && v.isKeyDown()) { v.release(); v.sustained = false; }

    if (playMode == 3) // unison stack
    {
        const int stack = clamp ((int) std::lround (pv[StackVoices]), 1, 8);
        const float det = pv[StackDetune] * 0.5f; // semitones max spread
        for (int s = 0; s < stack; ++s)
        {
            const float pos = stack == 1 ? 0.0f : -1.0f + 2.0f * (float) s / (float) (stack - 1);
            Voice* v = allocateVoice();
            startVoice (v, note, vel, ch, false, pos * det, pos * 0.8f * pv[Spread]);
        }
    }
    else
    {
        Voice* v = allocateVoice();
        startVoice (v, note, vel, ch, false, 0, 0);
    }
    lastPlayedPitch = (float) note;
}

void Synth::noteOff (int note, int ch) noexcept
{
    if (playMode == 1 || playMode == 2)
    {
        for (int i = 0; i < monoCount; ++i) if (monoStack[i] == note) { for (int k = i; k < monoCount - 1; ++k) { monoStack[k] = monoStack[k + 1]; monoVel[k] = monoVel[k + 1]; } --monoCount; break; }
        Voice* cur = nullptr;
        for (auto& v : voices) if (v.isActive() && ! v.isStealing() && v.isKeyDown()) { cur = &v; break; }
        if (cur == nullptr) return;
        if (monoCount > 0)
        {
            const int back = monoStack[monoCount - 1];
            if (cur->note != back)
            {
                // return to the previously held note (legato glide)
                cur->setTargetPitch ((float) back); cur->note = back;
                lastPlayedPitch = (float) back;
            }
        }
        else if (sustainDown) cur->sustained = true;
        else cur->release();
        return;
    }
    for (auto& v : voices)
        if (v.isActive() && v.note == note && v.isKeyDown() && (! mpe || v.channel == ch))
        {
            if (sustainDown) v.sustained = true;
            else v.release();
        }
}

void Synth::allNotesOff (bool hard) noexcept
{
    for (auto& v : voices) { if (hard) v.hardStop(); else v.release(); }
    monoCount = 0;
    arp.reset();
}

void Synth::handleEvent (const MidiEvent& e) noexcept
{
    midiEventCounter.fetch_add (1, std::memory_order_relaxed);
    const int ch = clamp ((int) e.channel, 1, 16);
    switch (e.type)
    {
        case MidiEvent::NoteOn:
            if (e.value <= 0.0f) noteOff (e.data1, ch);
            else noteOn (e.data1, e.value, ch);
            break;
        case MidiEvent::NoteOff: noteOff (e.data1, ch); break;
        case MidiEvent::PitchBend:
            if (mpe && ch >= 2)
            {
                chanBend[ch] = e.value;
                for (auto& v : voices) if (v.isActive() && v.channel == ch) v.mpeBend = e.value * mpeRange;
            }
            else gs.pitchBend = e.value;
            break;
        case MidiEvent::ChannelPressure:
            if (mpe && ch >= 2)
            {
                chanPressure[ch] = e.value;
                for (auto& v : voices) if (v.isActive() && v.channel == ch) v.mpePressure = e.value;
            }
            else gs.aftertouch = e.value;
            break;
        case MidiEvent::PolyPressure:
            for (auto& v : voices) if (v.isActive() && v.note == e.data1) v.polyAT = e.value;
            break;
        case MidiEvent::Controller:
            switch (e.data1)
            {
                case 1: gs.modWheel = e.value; break;
                case 11: gs.expression = e.value; break;
                case 64:
                {
                    const bool down = e.value >= 0.5f;
                    if (sustainDown && ! down)
                        for (auto& v : voices) if (v.isActive() && v.sustained) { v.sustained = false; v.release(); }
                    sustainDown = down;
                    break;
                }
                case 74:
                    if (mpe && ch >= 2) { chanTimbre[ch] = e.value; for (auto& v : voices) if (v.isActive() && v.channel == ch) v.mpeTimbre = e.value; }
                    else gs.timbre = e.value;
                    break;
                case 120: allNotesOff (true); break;
                case 123: allNotesOff (false); break;
                default: break;
            }
            break;
        case MidiEvent::AllNotesOff: allNotesOff (false); break;
    }
}

// ------------------------------------------------------------------------------------------ global mod
void Synth::updateGlobalModulation (int n, const Transport& tr) noexcept
{
    for (int l = 0; l < kNumLfos; ++l)
    {
        const LfoSettings& ls = bs.lfo[l];
        const bool sync = pv[lfoParam (l, Lfo1_Sync)] > 0.5f;
        if (sync && tr.playing && tr.hasPpq)
        {
            const double beats = divisionToBeats ((int) std::lround (pv[lfoParam (l, Lfo1_Div)]));
            const double ph = tr.ppqAtBlockStart / beats;
            globalLfo[l].phase = (float) (ph - std::floor (ph));
            globalLfo[l].advance (ls, 0, (float) sampleRate);
        }
        else
        {
            LfoSettings free = ls; free.oneShot = false; free.fadeSec = 0;
            globalLfo[l].advance (free, n, (float) sampleRate);
        }
        gs.globalLfoPhase[l] = globalLfo[l].phase;
        lfoView[l].store (globalLfo[l].valueL, std::memory_order_relaxed);
    }
    gs.stepSeq = seq.advance (n, sampleRate, tr, seqSettings);
    seqStep.store (seq.currentStep(), std::memory_order_relaxed);
    seqOut.store (gs.stepSeq, std::memory_order_relaxed);
    gs.envFollow = envFollow;
    gs.macro1 = pv[Macro1]; gs.macro2 = pv[Macro2];

    // global context: newest voice's sources with free-running LFOs
    float src[NumModSources] {};
    const Voice* newest = nullptr;
    for (auto& v : voices) if (v.isActive() && (newest == nullptr || v.noteAge > newest->noteAge)) newest = &v;
    if (newest) std::memcpy (src, newest->srcValues, sizeof (src));
    for (int l = 0; l < kNumLfos; ++l) src[SrcLfo1 + l] = globalLfo[l].valueL;
    src[SrcStepSeq] = gs.stepSeq; src[SrcEnvFollow] = gs.envFollow; src[SrcModWheel] = gs.modWheel;
    src[SrcAftertouch] = gs.aftertouch; src[SrcPitchBend] = gs.pitchBend; src[SrcExpression] = gs.expression;
    src[SrcMacro1] = gs.macro1; src[SrcMacro2] = gs.macro2;
    bs.matrix.evaluate (src, src, gmods, true);
}

// ------------------------------------------------------------------------------------------ render
void Synth::renderVoices (int start, int len) noexcept
{
    if (len <= 0) return;
    float* bl[kNumEngines] = { bus[0][0].data() + start, bus[1][0].data() + start, bus[2][0].data() + start };
    float* br[kNumEngines] = { bus[0][1].data() + start, bus[1][1].data() + start, bus[2][1].data() + start };
    const float bend = mpe ? 0.0f : gs.pitchBend * bendRange;
    for (auto& v : voices) if (v.isActive()) v.render (bl, br, len, bs, gs, bend);
}

void Synth::processChunk (float* outL, float* outR, int n, const MidiEvent* ev, int numEv, const Transport& tr) noexcept
{
    // ---- arpeggiator: keyboard notes feed the arp, which generates the played notes
    const bool arpOn = pv[ArpOn] > 0.5f;
    chunkEvents.clear();
    if (arpOn != arpWasOn)
    {
        if (! arpOn)
        {
            MidiEvent offs[32];
            const int k = arp.flush (offs, 32, 0);
            for (int i = 0; i < k; ++i) chunkEvents.push_back (offs[i]);
            arp.reset();
        }
        else for (auto& v : voices) v.release();
        arpWasOn = arpOn;
    }
    if (arpOn)
    {
        for (int i = 0; i < numEv; ++i)
        {
            const MidiEvent& e = ev[i];
            if (e.type == MidiEvent::NoteOn && e.value > 0.0f) arp.noteOn (e.data1, e.value, arpSettings);
            else if (e.type == MidiEvent::NoteOff || (e.type == MidiEvent::NoteOn && e.value <= 0.0f)) arp.noteOff (e.data1, arpSettings);
            else chunkEvents.push_back (e);
            if (e.type == MidiEvent::Controller && e.data1 == 64 && e.value < 0.5f && arpSettings.hold) {}
        }
        const int k = arp.process (n, sampleRate, tr, arpSettings, arpEvents.data(), (int) arpEvents.size());
        arpStep.store (arp.currentStep(), std::memory_order_relaxed);
        // merge (both lists sorted by offset)
        merged.clear();
        size_t a = 0; int b = 0;
        while (a < chunkEvents.size() || b < k)
        {
            if (b >= k || (a < chunkEvents.size() && chunkEvents[a].sampleOffset <= arpEvents[(size_t) b].sampleOffset)) merged.push_back (chunkEvents[a++]);
            else merged.push_back (arpEvents[(size_t) b++]);
        }
    }
    else
    {
        merged.clear();
        for (auto& e : chunkEvents) merged.push_back (e);
        for (int i = 0; i < numEv; ++i) merged.push_back (ev[i]);
    }

    updateGlobalModulation (n, tr);

    for (auto& e : bus) for (auto& c : e) std::fill (c.begin(), c.begin() + n, 0.0f);

    int pos = 0;
    for (auto& e : merged)
    {
        const int at = clamp (e.sampleOffset, 0, n - 1);
        if (at > pos) { renderVoices (pos, at - pos); pos = at; }
        handleEvent (e);
    }
    renderVoices (pos, n - pos);

    // ---- engine buses → dry / FX send
    const float sendMod = gmods.d[DstFxSendAll];
    for (int i = 0; i < n; ++i) { dryL[(size_t) i] = dryR[(size_t) i] = fxL[(size_t) i] = fxR[(size_t) i] = 0.0f; }
    for (int e = 0; e < kNumEngines; ++e)
    {
        const float s1 = clamp (bs.eng[e].send + sendMod, 0.0f, 1.0f);
        const float s0 = sendPrev[e];
        sendPrev[e] = s1;
        const float* l = bus[e][0].data(); const float* r = bus[e][1].data();
        for (int i = 0; i < n; ++i)
        {
            const float s = s0 + (s1 - s0) * (float) (i + 1) / (float) n;
            fxL[(size_t) i] += l[i] * s; fxR[(size_t) i] += r[i] * s;
            dryL[(size_t) i] += l[i] * (1.0f - s); dryR[(size_t) i] += r[i] * (1.0f - s);
        }
    }

    // envelope follower on the pre-FX signal
    {
        float pk = 0.0f;
        for (int i = 0; i < n; ++i) pk = std::max (pk, std::max (std::fabs (fxL[(size_t) i] + dryL[(size_t) i]), std::fabs (fxR[(size_t) i] + dryR[(size_t) i])));
        const float t = (float) n / (float) sampleRate;
        const float coef = pk > envFollow ? 1.0f - std::exp (-t / 0.005f) : 1.0f - std::exp (-t / 0.18f);
        envFollow += (clamp (pk, 0.0f, 1.0f) - envFollow) * coef;
        envFollowOut.store (envFollow, std::memory_order_relaxed);
    }

    GlobalMods gm;
    gm.distDrive = gmods.d[DstDistDrive]; gm.delayTime = gmods.d[DstDelayTime]; gm.delayFb = gmods.d[DstDelayFb];
    gm.reverbMix = gmods.d[DstReverbMix]; gm.chorusDepth = gmods.d[DstChorusDepth]; gm.stutterMix = gmods.d[DstStutterMix];
    gm.crush = gmods.d[DstCrushAmount];
    fx.update (pv, tr, gm);
    fx.process (fxL.data(), fxR.data(), n, tr);

    // ---- master filter + gain
    const bool mfOn = pv[MfOn] > 0.5f;
    if (mfOn)
    {
        static const FilterType map[6] = { FilterType::LP12, FilterType::LP24, FilterType::HP, FilterType::BP, FilterType::Notch, FilterType::Ladder };
        const FilterType t = map[clamp ((int) std::lround (pv[MfType]), 0, 5)];
        const float cut = clamp (pv[MfCutoff] * std::exp2 (gmods.d[DstMasterCutoff] * 6.0f), 20.0f, 20000.0f);
        for (auto& f : masterFilt) { f.setType (t); f.update (cut, pv[MfReso], pv[MfDrive], 0.0f, 440.0f, (float) sampleRate); }
    }
    masterGain.setTarget (dbToGain (pv[MasterVol]));
    float pl = 0, pr = 0;
    int sw = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        float l = dryL[(size_t) i] + fxL[(size_t) i];
        float r = dryR[(size_t) i] + fxR[(size_t) i];
        if (mfOn) { l = masterFilt[0].process (l); r = masterFilt[1].process (r); }
        const float g = masterGain.next();
        l *= g; r *= g;
        // safety: soft ceiling above 0 dBFS and NaN guard
        if (! (std::fabs (l) < 8.0f)) l = 0.0f;
        if (! (std::fabs (r) < 8.0f)) r = 0.0f;
        if (std::fabs (l) > 0.98f) l = fastTanh (l);
        if (std::fabs (r) > 0.98f) r = fastTanh (r);
        outL[i] = l; outR[i] = r;
        pl = std::max (pl, std::fabs (l)); pr = std::max (pr, std::fabs (r));
        scope[sw] = 0.5f * (l + r);
        sw = (sw + 1) & (kScopeSize - 1);
    }
    scopeWrite.store (sw, std::memory_order_release);
    peakL.store (std::max (pl, peakL.load (std::memory_order_relaxed) * 0.93f), std::memory_order_relaxed);
    peakR.store (std::max (pr, peakR.load (std::memory_order_relaxed) * 0.93f), std::memory_order_relaxed);
}

void Synth::process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents, const Transport& tr) noexcept
{
    ScopedNoDenormals noDenormals;
    snapshotParams();
    buildSettings (tr);
    curSetA = slots[0].acquire();
    curSetB = slots[1].acquire();

    int evIndex = 0;
    for (int off = 0; off < n; off += kInternalBlock)
    {
        const int m = std::min (kInternalBlock, n - off);
        // collect events for this chunk, rebased to the chunk start
        MidiEvent local[256];
        int cnt = 0;
        while (evIndex < numEvents && events[evIndex].sampleOffset < off + m)
        {
            if (cnt < 256) { local[cnt] = events[evIndex]; local[cnt].sampleOffset -= off; if (local[cnt].sampleOffset < 0) local[cnt].sampleOffset = 0; ++cnt; }
            ++evIndex;
        }
        Transport t = tr;
        if (tr.hasPpq) t.ppqAtBlockStart = tr.ppqAtBlockStart + (double) off / sampleRate * (tr.bpm / 60.0);
        processChunk (outL + off, outR + off, m, local, cnt, t);
    }
    // late events beyond n (should not happen) are handled at the end
    for (; evIndex < numEvents; ++evIndex) handleEvent (events[evIndex]);

    int count = 0;
    for (auto& v : voices) if (v.isActive()) ++count;
    activeVoiceCount.store (count, std::memory_order_relaxed);
    blockCounter.fetch_add (1, std::memory_order_release);
}
} // namespace vox
