// VOXERA – tempo-synchronised arpeggiator (Up, Down, Up/Down, Random, As Played, Chord, Octave)
#pragma once
#include "../Core/Transport.h"
#include "../Core/Params.h"
#include "../DSP/Common.h"

namespace vox
{
struct ArpSettings
{
    int mode = 0;
    bool sync = true;
    int div = 13;
    float rateHz = 8.0f, gate = 0.6f, swing = 0.0f;
    int octaves = 1, velMode = 0, fixedVel = 100;
    bool hold = false, retrig = true;
};

class Arpeggiator
{
public:
    static constexpr int kMaxNotes = 32, kMaxSeq = kMaxNotes * 4 * 2, kMaxPending = 16;

    void reset() noexcept { numHeld = 0; numKeysDown = 0; step = 0; pendingCount = 0; countdown = 0; dir = 1; freeRunning = false; hostStepValid = false; }

    // ---- input from the keyboard (called by the synth when the arp is enabled)
    void noteOn (int note, float vel, const ArpSettings& s) noexcept
    {
        if (numKeysDown == 0 && s.hold) numHeld = 0;  // new chord replaces the latched one
        const bool wasEmpty = numHeld == 0;
        ++numKeysDown;
        for (int i = 0; i < numHeld; ++i) if (held[i].note == note) { held[i].vel = vel; held[i].down = true; return; }
        if (numHeld < kMaxNotes) { held[numHeld] = { note, vel, true, orderCounter++ }; ++numHeld; }
        if (wasEmpty && s.retrig) { step = 0; dir = 1; countdown = 0; freeRunning = false; }
    }
    void noteOff (int note, const ArpSettings& s) noexcept
    {
        numKeysDown = std::max (0, numKeysDown - 1);
        for (int i = 0; i < numHeld; ++i)
            if (held[i].note == note)
            {
                held[i].down = false;
                if (! s.hold) { for (int k = i; k < numHeld - 1; ++k) held[k] = held[k + 1]; --numHeld; }
                return;
            }
    }
    void releaseLatch() noexcept { if (numKeysDown == 0) numHeld = 0; }
    bool hasNotes() const noexcept { return numHeld > 0; }

    /** Generate note events for this block. out receives at most maxOut events. Returns count. */
    int process (int numSamples, double sr, const Transport& tr, const ArpSettings& s, MidiEvent* out, int maxOut) noexcept
    {
        int n = 0;
        if (! s.hold && numKeysDown == 0) numHeld = 0;
        const double bpm = tr.bpm > 1.0 ? tr.bpm : 120.0;
        const double spb = sr * 60.0 / bpm; // samples per beat
        const double stepBeats = divisionToBeats (s.div);
        const double stepSamples = s.sync ? stepBeats * spb : sr / std::max (0.1, (double) s.rateHz);
        const bool hostLocked = s.sync && tr.playing && tr.hasPpq;

        for (int i = 0; i < numSamples; ++i)
        {
            // pending note-offs
            for (int p = 0; p < pendingCount;)
            {
                if (--pending[p].remain <= 0)
                {
                    if (n < maxOut) out[n++] = { MidiEvent::NoteOff, 1, (uint8_t) pending[p].note, 0, 0.0f, i };
                    pending[p] = pending[--pendingCount];
                }
                else ++p;
            }

            bool fire = false;
            if (hostLocked)
            {
                // step index derived from host position (robust against floating-point jitter)
                const double ppq = tr.ppqAtBlockStart + (double) i / spb;
                const double pos = ppq / stepBeats;
                long k = (long) std::floor (pos);
                const double frac = pos - (double) k;
                if ((k & 1) && frac < s.swing * 0.5) --k; // swung odd steps start later
                if (! freeRunning && hostStepValid)
                {
                    if (k != hostStep)
                    {
                        if (k == hostStep + 1) fire = true;
                        else if (k > hostStep + 1 || k < hostStep) fire = frac < 0.05; // transport jump
                    }
                }
                else fire = frac < 0.05 || ! hostStepValid;
                hostStep = k;
                hostStepValid = true;
                freeRunning = false;
            }
            else
            {
                if (! freeRunning) { countdown = 0; freeRunning = true; hostStepValid = false; }
                countdown -= 1.0;
                if (countdown <= 0.0)
                {
                    fire = true;
                    const double sw = ((step & 1) ? -1.0 : 1.0) * s.swing * 0.5 * stepSamples;
                    countdown += stepSamples + sw;
                }
            }

            if (fire && numHeld > 0) n = fireStep (s, stepSamples, i, out, n, maxOut);
        }
        return n;
    }

    int currentStep() const noexcept { return step; }

    /** Emit note-offs for every sounding arp note (used when the arp is switched off). */
    int flush (MidiEvent* out, int maxOut, int offset) noexcept
    {
        int n = 0;
        for (int p = 0; p < pendingCount && n < maxOut; ++p)
            out[n++] = { MidiEvent::NoteOff, 1, (uint8_t) pending[p].note, 0, 0.0f, offset };
        pendingCount = 0;
        return n;
    }

private:
    struct Held { int note; float vel; bool down; unsigned order; };

    int buildSequence (const ArpSettings& s, int* seq) const noexcept
    {
        // sorted copy
        Held sorted[kMaxNotes];
        for (int i = 0; i < numHeld; ++i) sorted[i] = held[i];
        const bool byOrder = s.mode == 4;
        for (int i = 1; i < numHeld; ++i)
            for (int j = i; j > 0; --j)
            {
                const bool swap = byOrder ? sorted[j].order < sorted[j - 1].order : sorted[j].note < sorted[j - 1].note;
                if (! swap) break;
                std::swap (sorted[j], sorted[j - 1]);
            }
        const int oct = clamp (s.octaves, 1, 4);
        int len = 0;
        if (s.mode == 6) // Octave: each note through all octaves
        {
            for (int k = 0; k < numHeld; ++k) for (int o = 0; o < oct; ++o) seq[len++] = sorted[k].note + 12 * o;
        }
        else
        {
            for (int o = 0; o < oct; ++o) for (int k = 0; k < numHeld; ++k) seq[len++] = sorted[k].note + 12 * o;
        }
        return len;
    }

    float velocityFor (int note, const ArpSettings& s) const noexcept
    {
        if (s.velMode == 1) return (float) s.fixedVel / 127.0f;
        if (s.velMode == 2) return clamp ((float) s.fixedVel / 127.0f + ((step % 4) == 0 ? 0.2f : -0.15f), 0.05f, 1.0f);
        for (int i = 0; i < numHeld; ++i)
        {
            const int d = note - held[i].note;
            if (d >= 0 && d % 12 == 0) return held[i].vel;
        }
        return numHeld > 0 ? held[0].vel : 0.8f;
    }

    int fireStep (const ArpSettings& s, double stepSamples, int offset, MidiEvent* out, int n, int maxOut) noexcept
    {
        int seq[kMaxSeq];
        const int len = buildSequence (s, seq);
        if (len == 0) return n;
        const int gateSamples = std::max (1, (int) (stepSamples * clamp (s.gate, 0.05f, 1.5f)));

        auto emit = [&] (int note)
        {
            note = clamp (note, 0, 127);
            for (int p = 0; p < pendingCount; ++p)
                if (pending[p].note == note)
                {
                    if (n < maxOut) out[n++] = { MidiEvent::NoteOff, 1, (uint8_t) note, 0, 0.0f, offset };
                    pending[p] = pending[--pendingCount];
                    break;
                }
            if (n < maxOut) out[n++] = { MidiEvent::NoteOn, 1, (uint8_t) note, 0, velocityFor (note, s), offset };
            if (pendingCount < kMaxPending) pending[pendingCount++] = { note, gateSamples };
        };

        switch (s.mode)
        {
            case 5: // chord
                for (int k = 0; k < numHeld; ++k) for (int o = 0; o < clamp (s.octaves, 1, 4); ++o)
                    if ((step % clamp (s.octaves, 1, 4)) == o) emit (held[k].note + 12 * o);
                break;
            case 3: emit (seq[rng.range (len)]); break; // random
            case 1: emit (seq[(len - 1) - (step % len)]); break; // down
            case 2: // up/down without repeating the ends
            {
                const int period = len <= 1 ? 1 : 2 * len - 2;
                const int k = step % period;
                emit (seq[k < len ? k : period - k]);
                break;
            }
            default: emit (seq[step % len]); break; // up, as played, octave
        }
        ++step;
        if (step > 1 << 20) step = 0;
        return n;
    }

    Held held[kMaxNotes];
    int numHeld = 0, numKeysDown = 0, step = 0, dir = 1;
    unsigned orderCounter = 0;
    long hostStep = 0;
    bool hostStepValid = false;
    double countdown = 0;
    bool freeRunning = false;
    struct Pending { int note; int remain; } pending[kMaxPending];
    int pendingCount = 0;
    Rng rng { 0xA4B1u };
};
} // namespace vox
