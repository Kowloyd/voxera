// VOXERA – Engine 2: multisample player with loop crossfade, reverse, granular and formant-lock modes
#pragma once
#include "SampleSet.h"
#include "../../DSP/Common.h"

namespace vox
{
enum class SampleMode : int { Classic = 0, Granular, FormantLock };

struct SampleSettings
{
    SampleMode mode = SampleMode::Classic;
    float start = 0, end = 1, loopStart = 0.3f, loopEnd = 0.9f, xfade = 0.15f;
    bool loop = true, reverse = false, roundRobin = true;
    float pitchSt = 0, formantSt = 0;
    float grainPos = 0.35f, scanSpeed = 0.25f, grainSizeMs = 90, density = 3, texture = 0.5f, random = 0.15f;
    float blend = 0.0f; // A/B morph
};

struct SampleMods
{
    float noteSt = 60;     // final pitch in MIDI-note units (incl. glide/bend/tuning)
    float posMod = 0, pitchMod = 0, densityMod = 0, sizeMod = 0, formantMod = 0;
};

/** One playback stream from one sample set. */
class SamplePlayer
{
public:
    static constexpr int kMaxGrains = 24;

    void start (const SampleSet* s, int note, int vel, unsigned rr, const SampleSettings& st, uint32_t seed) noexcept
    {
        release();
        set = s;
        rng.seed (seed);
        zone = set ? set->find (note, vel, rr, st.roundRobin) : nullptr;
        if (set && zone) set->users.fetch_add (1, std::memory_order_relaxed);
        else { set = nullptr; zone = nullptr; }
        finished = (zone == nullptr);
        const int len = zone ? zone->length() : 0;
        pos = (double) (clamp (st.start, 0.0f, 0.99f) * (float) len);
        scanPos = (double) (st.grainPos * (float) len);
        grainTimer = 0.0;
        for (auto& g : grains) g.active = false;
    }

    void release() noexcept
    {
        if (set) set->users.fetch_sub (1, std::memory_order_relaxed);
        set = nullptr; zone = nullptr; finished = true;
    }

    bool isFinished() const noexcept { return finished; }

    void render (float* L, float* R, int n, const SampleSettings& st, const SampleMods& m, float hostSr, float gain) noexcept
    {
        if (finished || zone == nullptr || gain <= 0.0f) return;
        switch (st.mode)
        {
            case SampleMode::Classic:     renderClassic (L, R, n, st, m, hostSr, gain); break;
            case SampleMode::Granular:    renderGrains (L, R, n, st, m, hostSr, gain, false); break;
            case SampleMode::FormantLock: renderGrains (L, R, n, st, m, hostSr, gain, true); break;
        }
    }

    ~SamplePlayer() { release(); }

private:
    inline float readAt (const std::vector<float>& d, double p) const noexcept
    {
        const int len = (int) d.size();
        int i = (int) p;
        const float f = (float) (p - (double) i);
        auto at = [&] (int k) { return (k >= 0 && k < len) ? d[(size_t) k] : 0.0f; };
        return hermite (at (i - 1), at (i), at (i + 1), at (i + 2), f);
    }
    inline void readStereo (double p, bool rev, float& l, float& r) const noexcept
    {
        const double q = rev ? (double) (zone->length() - 1) - p : p;
        l = readAt (zone->left, q);
        r = zone->stereo() ? readAt (zone->right, q) : l;
    }

    void renderClassic (float* L, float* R, int n, const SampleSettings& st, const SampleMods& m, float hostSr, float gain) noexcept
    {
        const int len = zone->length();
        const double ratio = (double) semitonesToRatio (m.noteSt + st.pitchSt + m.pitchMod - (float) zone->rootKey)
                             * zone->sampleRate / (double) hostSr;
        double endP = (double) (clamp (st.end, 0.01f, 1.0f) * (float) len);
        double ls = (double) (clamp (st.loopStart, 0.0f, 0.98f) * (float) len);
        double le = (double) (clamp (st.loopEnd, 0.02f, 1.0f) * (float) len);
        if (le < ls + 64) le = std::min ((double) len, ls + 64);
        endP = std::max (endP, 1.0);
        const double loopLen = le - ls;
        double xf = std::min ((double) st.xfade * loopLen, ls);
        xf = std::min (xf, loopLen * 0.5);

        for (int i = 0; i < n; ++i)
        {
            float l, r;
            if (st.loop && pos >= le - xf && xf > 1.0)
            {
                const float a = (float) ((pos - (le - xf)) / xf);
                float l2, r2;
                readStereo (pos, st.reverse, l, r);
                readStereo (pos - loopLen, st.reverse, l2, r2);
                const float ga = std::sqrt (1.0f - a), gb = std::sqrt (a);
                l = l * ga + l2 * gb; r = r * ga + r2 * gb;
            }
            else readStereo (pos, st.reverse, l, r);

            // short declick fade at the very end of a non-looped sample
            if (! st.loop)
            {
                const double remain = endP - pos;
                if (remain < 64.0) { const float f = (float) std::max (0.0, remain / 64.0); l *= f; r *= f; }
            }
            L[i] += l * gain; R[i] += r * gain;

            pos += ratio;
            if (st.loop) { if (pos >= le) pos -= loopLen; }
            else if (pos >= endP) { finished = true; return; }
        }
    }

    struct Grain
    {
        bool active = false;
        double readPos = 0, rate = 1;
        int age = 0, length = 1;
        float pan = 0, amp = 1;
    };

    void spawnGrain (const SampleSettings& st, const SampleMods& m, float hostSr, bool formantLock, float targetHz) noexcept
    {
        Grain* g = nullptr;
        for (auto& gr : grains) if (! gr.active) { g = &gr; break; }
        if (g == nullptr) return;
        const int len = zone->length();
        const double srcRatio = zone->sampleRate / (double) hostSr;
        const float rnd = st.random;
        double startPos = scanPos + (double) (rng.bi() * rnd * 0.1f * (float) len);

        if (formantLock && zone->rootHz > 0.0f)
        {
            // pitch-synchronous grain: two source periods, read at formant ratio
            const double period = zone->sampleRate / (double) zone->rootHz;
            startPos = std::floor (startPos / period) * period;
            g->rate = (double) semitonesToRatio (st.formantSt + m.formantMod) * srcRatio;
            g->length = std::max (8, (int) (2.0 * period / g->rate));
            (void) targetHz;
        }
        else
        {
            const float sizeMs = clamp (st.grainSizeMs * (1.0f + m.sizeMod * 0.9f), 5.0f, 1000.0f);
            g->length = std::max (16, (int) (sizeMs * 0.001f * hostSr));
            const float pitch = m.noteSt + st.pitchSt + m.pitchMod - (float) zone->rootKey
                                + rng.bi() * rnd * 0.6f;
            g->rate = (double) semitonesToRatio (pitch) * srcRatio;
        }
        const double span = (double) g->length * g->rate;
        startPos = std::fmod (startPos, (double) len);
        if (startPos < 0) startPos += (double) len;
        if (startPos + span >= (double) len) startPos = std::max (0.0, (double) len - span - 4.0);
        g->readPos = startPos;
        g->age = 0;
        g->pan = rng.bi() * rnd;
        g->amp = 1.0f - rng.uni() * rnd * 0.4f;
        g->active = true;
    }

    void renderGrains (float* L, float* R, int n, const SampleSettings& st, const SampleMods& m, float hostSr, float gain,
                       bool formantLock) noexcept
    {
        const int len = zone->length();
        const float targetHz = midiToHz (m.noteSt + st.pitchSt + m.pitchMod);
        double interval;
        float norm;
        if (formantLock && zone->rootHz > 0.0f)
        {
            interval = (double) hostSr / (double) targetHz;            // one grain per output period
            norm = 0.85f;
        }
        else
        {
            const float dens = clamp (st.density + m.densityMod * 7.0f, 1.0f, 8.0f);
            const float sizeMs = clamp (st.grainSizeMs * (1.0f + m.sizeMod * 0.9f), 5.0f, 1000.0f);
            interval = (double) (sizeMs * 0.001f * hostSr / dens);
            norm = 1.0f / std::sqrt (dens * 0.5f + 0.5f);
        }
        const double scanInc = (double) st.scanSpeed * zone->sampleRate / (double) hostSr;
        const double posTarget = (double) (clamp (st.grainPos + m.posMod, 0.0f, 1.0f) * (float) len);
        const float tex = st.texture; // 0 = smooth Hann, 1 = sharp trapezoid

        for (int i = 0; i < n; ++i)
        {
            grainTimer -= 1.0;
            if (grainTimer <= 0.0)
            {
                spawnGrain (st, m, hostSr, formantLock, targetHz);
                const double jitter = formantLock ? 0.0 : (double) (rng.bi() * st.random * 0.3f);
                grainTimer += interval * (1.0 + jitter);
            }
            float accL = 0.0f, accR = 0.0f;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                const float ph = (float) g.age / (float) g.length;
                float w = 0.5f - 0.5f * std::cos (kTwoPi * ph);
                if (tex > 0.0f)
                {
                    const float trap = clamp (std::min (ph, 1.0f - ph) * (2.0f + 18.0f * tex), 0.0f, 1.0f);
                    w = lerp (w, trap, tex);
                }
                float l, r;
                readStereo (g.readPos, st.reverse, l, r);
                w *= g.amp;
                accL += l * w * (1.0f - std::max (0.0f, g.pan));
                accR += r * w * (1.0f + std::min (0.0f, g.pan));
                g.readPos += g.rate;
                if (++g.age >= g.length) g.active = false;
            }
            L[i] += accL * gain * norm;
            R[i] += accR * gain * norm;

            // scan (time-stretch: independent of pitch)
            scanPos += scanInc;
            if (scanInc == 0.0) scanPos += (posTarget - scanPos) * 0.001;
            if (scanPos >= (double) len) scanPos -= (double) len;
            if (scanPos < 0.0) scanPos += (double) len;
        }
        // keep position modulation responsive
        if (std::fabs (m.posMod) > 1.0e-4f) scanPos += (posTarget - scanPos) * 0.05;
    }

    const SampleSet* set = nullptr;
    const SampleZone* zone = nullptr;
    double pos = 0, scanPos = 0, grainTimer = 0;
    bool finished = true;
    Grain grains[kMaxGrains];
    Rng rng;
};

/** Engine-2 voice: two players (set A and set B) with morph/blend. */
class SampleVoice
{
public:
    void start (const SampleSet* a, const SampleSet* b, int note, int vel, unsigned rr, const SampleSettings& st, uint32_t seed) noexcept
    {
        pa.start (a, note, vel, rr, st, seed);
        if (b != nullptr) pb.start (b, note, vel, rr, st, seed ^ 0xA5A5u);
        else pb.release();
    }
    void stop() noexcept { pa.release(); pb.release(); }
    bool isFinished() const noexcept { return pa.isFinished() && pb.isFinished(); }

    void render (float* L, float* R, int n, const SampleSettings& st, const SampleMods& m, float sr) noexcept
    {
        const float b = clamp (st.blend, 0.0f, 1.0f);
        const float ga = 1.6f * std::cos (b * kPi * 0.5f), gb = 1.6f * std::sin (b * kPi * 0.5f);
        pa.render (L, R, n, st, m, sr, ga);
        pb.render (L, R, n, st, m, sr, gb);
    }

private:
    SamplePlayer pa, pb;
};
} // namespace vox
