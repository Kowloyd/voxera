// VOXERA – effect modules. All memory is allocated in prepare(); process() is real-time safe.
#pragma once
#include "../Filters/Filters.h"
#include "../Core/Transport.h"
#include "../Core/Params.h"
#include <vector>

namespace vox
{
/** Per-block linear ramp for wet/dry and gains (click-free automation). */
struct Ramp
{
    float last = 0.0f;
    bool init = false;
    template <typename F> void run (float target, int n, F&& f) noexcept
    {
        if (! init) { last = target; init = true; }
        const float step = (target - last) / (float) std::max (1, n);
        float v = last;
        for (int i = 0; i < n; ++i) { v += step; f (i, v); }
        last = target;
    }
};

/** 2x oversampler for nonlinear stages (IIR anti-imaging / anti-aliasing). */
struct Oversampler2x
{
    Biquad up1, up2, dn1, dn2;
    void prepare (float sr)
    {
        for (auto* b : { &up1, &dn1 }) b->lowPass (sr * 0.45f, 0.5412f, sr * 2.0f);
        for (auto* b : { &up2, &dn2 }) b->lowPass (sr * 0.45f, 1.3066f, sr * 2.0f);
    }
    void reset() { up1.reset(); up2.reset(); dn1.reset(); dn2.reset(); }
    template <typename F> inline float process (float x, F&& nonlin) noexcept
    {
        const float a = up2.process (up1.process (x * 2.0f));
        const float b = up2.process (up1.process (0.0f));
        const float ya = dn2.process (dn1.process (nonlin (a)));
        (void) dn2.process (dn1.process (nonlin (b)));
        return ya;
    }
};

struct DCBlocker
{
    float x1 = 0, y1 = 0, r = 0.995f;
    inline float process (float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = flushDenormal (y); return y; }
    void reset() { x1 = y1 = 0; }
};

// =====================================================================================  1 Reverb
class Reverb
{
public:
    struct Settings { int type = 1; float mix = 0.25f, size = 0.6f, decay = 3.5f, damp = 0.45f, predelayMs = 15, width = 1; };

    void prepare (float sampleRate)
    {
        sr = sampleRate;
        for (auto& l : lines) l.prepare ((int) (sr * 0.35f));
        for (auto& a : diff) a.prepare ((int) (sr * 0.03f));
        pre.prepare ((int) (sr * 0.3f));
        reset();
    }
    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& a : diff) a.clear();
        pre.clear();
        for (auto& d : dampZ) d = 0;
        lfo = 0;
    }

    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        static const float baseMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
        static const float diffMs[4] = { 4.7f, 3.6f, 12.7f, 9.3f };
        const float typeScale[4] = { 0.35f, 1.0f, 0.6f, 1.7f };
        const float typeDiff[4]  = { 0.55f, 0.65f, 0.75f, 0.7f };
        const float typeMod[4]   = { 0.1f, 0.25f, 0.05f, 1.0f };
        const int t = clamp (s.type, 0, 3);
        const float scale = typeScale[t] * (0.5f + s.size);
        float len[8], g[8];
        const float rt = std::max (0.1f, s.decay * (t == 0 ? 0.4f : 1.0f));
        for (int i = 0; i < 8; ++i)
        {
            len[i] = clamp (baseMs[i] * scale * 0.001f * sr, 8.0f, (float) lines[i].size() - 16.0f);
            g[i] = std::pow (10.0f, -3.0f * len[i] / (rt * sr));
        }
        const float dampCoef = clamp (s.damp * (t == 2 ? 0.6f : 1.0f) * (t == 3 ? 1.2f : 1.0f), 0.0f, 0.95f);
        const float predelay = std::max (2.0f, s.predelayMs * 0.001f * sr);
        const float df = typeDiff[t];
        const float modDepth = typeMod[t] * 0.0012f * sr;
        const float lfoInc = 0.37f / sr;
        const float w = clamp (s.width, 0.0f, 1.0f);

        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            const float inMono = 0.5f * (L[i] + R[i]);
            pre.push (inMono);
            float x = pre.read (predelay);
            for (int k = 0; k < 4; ++k)
            {
                const float dl = diffMs[k] * 0.001f * sr * (0.6f + 0.4f * scale);
                const float d = diff[k].read (std::max (2.0f, dl));
                const float v = x + df * d;
                diff[k].push (v);
                x = d - df * v;
            }
            lfo += lfoInc; if (lfo >= 1.0f) lfo -= 1.0f;
            const float m1 = std::sin (kTwoPi * lfo) * modDepth, m2 = std::cos (kTwoPi * lfo) * modDepth;

            float o[8];
            for (int k = 0; k < 8; ++k)
            {
                const float dl = len[k] + ((k & 1) ? m1 : m2) * (k < 4 ? 1.0f : -0.7f);
                float v = lines[k].read (std::max (2.0f, dl));
                dampZ[k] = v + dampCoef * (dampZ[k] - v);
                o[k] = dampZ[k] * g[k];
            }
            // Hadamard 8x8 (fast butterfly), normalised
            for (int step = 1; step < 8; step <<= 1)
                for (int a = 0; a < 8; a += step << 1)
                    for (int b = a; b < a + step; ++b) { const float p = o[b], q = o[b + step]; o[b] = p + q; o[b + step] = p - q; }
            const float hn = 0.35355339f;
            for (int k = 0; k < 8; ++k) lines[k].push (flushDenormal (o[k] * hn + ((k & 1) ? x : -x) * 0.5f));

            const float wl = (o[0] + o[2] + o[4] + o[6]) * hn * 0.5f;
            const float wr = (o[1] + o[3] + o[5] + o[7]) * hn * 0.5f;
            const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * w;
            L[i] = L[i] * (1.0f - mix) + (mid + side) * mix * 1.4f;
            R[i] = R[i] * (1.0f - mix) + (mid - side) * mix * 1.4f;
        });
    }

private:
    float sr = 48000.0f;
    DelayLine lines[8], diff[4], pre;
    float dampZ[8] {};
    float lfo = 0;
    Ramp mixRamp;
};

// =====================================================================================  2 Stereo delay
class StereoDelay
{
public:
    struct Settings { float mix = 0.2f, timeMs = 350, fb = 0.4f, tone = 0.6f, spread = 0; bool pingPong = true; };
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        dl.prepare ((int) (sr * 4.2f)); dr.prepare ((int) (sr * 4.2f));
        reset();
    }
    void reset() { dl.clear(); dr.clear(); lpL.z = lpR.z = 0; hpL.reset(); hpR.reset(); smoothL = smoothR = -1; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float tl = clamp (s.timeMs * 0.001f * sr, 2.0f, sr * 4.0f);
        const float tr = clamp (tl * (1.0f + s.spread), 2.0f, sr * 4.0f);
        if (smoothL < 0) { smoothL = tl; smoothR = tr; }
        lpL.setCutoff (800.0f + s.tone * s.tone * 15000.0f, sr); lpR.a = lpL.a;
        hpL.highPass (60.0f + (1.0f - s.tone) * 200.0f, 0.7f, sr); hpR = hpL;
        const float fb = clamp (s.fb, 0.0f, 0.98f);
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            smoothL += (tl - smoothL) * 0.0005f; smoothR += (tr - smoothR) * 0.0005f;
            const float yl = dl.read (smoothL), yr = dr.read (smoothR);
            const float fl = hpL.process (lpL.process (yl)) * fb, fr = hpR.process (lpR.process (yr)) * fb;
            if (s.pingPong) { dl.push (fastTanh (0.5f * (L[i] + R[i]) + fr)); dr.push (fastTanh (fl)); }
            else { dl.push (fastTanh (L[i] + fl)); dr.push (fastTanh (R[i] + fr)); }
            L[i] = L[i] * (1.0f - mix * 0.5f) + yl * mix;
            R[i] = R[i] * (1.0f - mix * 0.5f) + yr * mix;
        });
    }
private:
    float sr = 48000.0f, smoothL = -1, smoothR = -1;
    DelayLine dl, dr;
    OnePole lpL, lpR;
    Biquad hpL, hpR;
    Ramp mixRamp;
};

// =====================================================================================  3 Tape delay
class TapeDelay
{
public:
    struct Settings { float mix = 0.25f, timeMs = 420, fb = 0.45f, wow = 0.3f, flutter = 0.2f, sat = 0.4f, tone = 0.45f; };
    void prepare (float sampleRate) { sr = sampleRate; line.prepare ((int) (sr * 1.7f)); reset(); }
    void reset() { line.clear(); lp.z = 0; hp.reset(); wowPh = 0; flutLp.z = 0; smooth = -1; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float base = clamp (s.timeMs * 0.001f * sr, 4.0f, sr * 1.55f);
        if (smooth < 0) smooth = base;
        lp.setCutoff (1200.0f + s.tone * 9000.0f, sr);
        hp.highPass (90.0f, 0.6f, sr);
        flutLp.setCutoff (9.0f, sr);
        const float drive = 1.0f + s.sat * 4.0f;
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            smooth += (base - smooth) * 0.0003f;
            wowPh += 0.55f / sr; if (wowPh >= 1.0f) wowPh -= 1.0f;
            const float wow = std::sin (kTwoPi * wowPh) * s.wow * 0.004f * sr;
            const float flut = flutLp.process (rng.bi()) * s.flutter * 0.0025f * sr * 6.0f;
            const float y = line.read (std::max (4.0f, smooth + wow + flut));
            const float fbSig = hp.process (lp.process (y)) * clamp (s.fb, 0.0f, 1.05f);
            line.push (fastTanh ((0.5f * (L[i] + R[i]) + fbSig) * drive) / std::sqrt (drive));
            L[i] = L[i] * (1.0f - mix * 0.5f) + y * mix;
            R[i] = R[i] * (1.0f - mix * 0.5f) + y * mix * 0.92f;
        });
    }
private:
    float sr = 48000.0f, wowPh = 0, smooth = -1;
    DelayLine line;
    OnePole lp, flutLp;
    Biquad hp;
    Rng rng { 77 };
    Ramp mixRamp;
};

// =====================================================================================  4 Chorus
class Chorus
{
public:
    struct Settings { float mix = 0.4f, rate = 0.6f, depth = 0.45f, width = 0.8f; int voices = 3; };
    void prepare (float sampleRate) { sr = sampleRate; dl.prepare ((int) (sr * 0.06f)); dr.prepare ((int) (sr * 0.06f)); reset(); }
    void reset() { dl.clear(); dr.clear(); ph = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const int v = clamp (s.voices, 1, 4);
        const float inc = s.rate / sr;
        const float base = 0.011f * sr, depth = s.depth * 0.007f * sr;
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            dl.push (L[i]); dr.push (R[i]);
            ph += inc; if (ph >= 1.0f) ph -= 1.0f;
            float wl = 0, wr = 0;
            for (int k = 0; k < v; ++k)
            {
                const float p = ph + (float) k / (float) v;
                const float m = std::sin (kTwoPi * p);
                const float mr = std::sin (kTwoPi * (p + 0.25f * s.width));
                wl += dl.read (base + depth * (1.0f + m) + (float) k * 0.0017f * sr);
                wr += dr.read (base + depth * (1.0f + mr) + (float) k * 0.0019f * sr);
            }
            const float g = 1.0f / std::sqrt ((float) v);
            L[i] = L[i] * (1.0f - mix * 0.5f) + wl * g * mix;
            R[i] = R[i] * (1.0f - mix * 0.5f) + wr * g * mix;
        });
    }
private:
    float sr = 48000.0f, ph = 0;
    DelayLine dl, dr;
    Ramp mixRamp;
};

// =====================================================================================  5 Flanger
class Flanger
{
public:
    struct Settings { float mix = 0.5f, rate = 0.25f, depth = 0.6f, fb = 0.5f, manual = 0.3f; };
    void prepare (float sampleRate) { sr = sampleRate; dl.prepare ((int) (sr * 0.02f)); dr.prepare ((int) (sr * 0.02f)); reset(); }
    void reset() { dl.clear(); dr.clear(); ph = 0; fl = fr = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float inc = s.rate / sr;
        const float minD = 0.0003f * sr, maxD = 0.008f * sr;
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            ph += inc; if (ph >= 1.0f) ph -= 1.0f;
            const float ml = 0.5f + 0.5f * std::sin (kTwoPi * ph), mr = 0.5f + 0.5f * std::sin (kTwoPi * (ph + 0.25f));
            const float cl = clamp (s.manual + (ml - 0.5f) * s.depth, 0.0f, 1.0f), cr = clamp (s.manual + (mr - 0.5f) * s.depth, 0.0f, 1.0f);
            const float yl = dl.read (minD + cl * cl * (maxD - minD)), yr = dr.read (minD + cr * cr * (maxD - minD));
            dl.push (L[i] + fastTanh (yl * s.fb)); dr.push (R[i] + fastTanh (yr * s.fb));
            L[i] = L[i] * (1.0f - mix * 0.5f) + yl * mix * 0.7f;
            R[i] = R[i] * (1.0f - mix * 0.5f) + yr * mix * 0.7f;
        });
    }
private:
    float sr = 48000.0f, ph = 0, fl = 0, fr = 0;
    DelayLine dl, dr;
    Ramp mixRamp;
};

// =====================================================================================  6 Phaser
class Phaser
{
public:
    struct Settings { float mix = 0.5f, rate = 0.3f, depth = 0.7f, fb = 0.4f; int stages = 6; };
    void prepare (float sampleRate) { sr = sampleRate; reset(); }
    void reset() { for (auto& z : zl) z = 0; for (auto& z : zr) z = 0; ph = 0; lastL = lastR = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const int st = s.stages;
        const float inc = s.rate / sr;
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            ph += inc; if (ph >= 1.0f) ph -= 1.0f;
            auto coef = [&] (float p)
            {
                const float m = 0.5f + 0.5f * std::sin (kTwoPi * p);
                const float f = 200.0f * std::pow (40.0f, m * s.depth);
                const float t = std::tan (kPi * clamp (f, 20.0f, sr * 0.45f) / sr);
                return (t - 1.0f) / (t + 1.0f);
            };
            const float al = coef (ph), ar = coef (ph + 0.2f);
            float xl = L[i] + lastL * s.fb, xr = R[i] + lastR * s.fb;
            for (int k = 0; k < st; ++k)
            {
                const float yl = al * xl + zl[k]; zl[k] = xl - al * yl; xl = yl;
                const float yr = ar * xr + zr[k]; zr[k] = xr - ar * yr; xr = yr;
            }
            lastL = flushDenormal (xl); lastR = flushDenormal (xr);
            L[i] = L[i] * (1.0f - mix * 0.5f) + xl * mix * 0.5f;
            R[i] = R[i] * (1.0f - mix * 0.5f) + xr * mix * 0.5f;
        });
    }
private:
    float sr = 48000.0f, ph = 0, lastL = 0, lastR = 0;
    float zl[12] {}, zr[12] {};
    Ramp mixRamp;
};

// =====================================================================================  7 Saturation
class Saturation
{
public:
    struct Settings { float mix = 1, drive = 0.3f, tone = 0.5f, bias = 0.2f; };
    void prepare (float sampleRate) { sr = sampleRate; osL.prepare (sr); osR.prepare (sr); reset(); }
    void reset() { osL.reset(); osR.reset(); dcL.reset(); dcR.reset(); toneL.z = toneR.z = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float g = 1.0f + s.drive * s.drive * 12.0f;
        const float b = s.bias * 0.3f;
        const float comp = 1.0f / (0.6f + 0.4f * std::sqrt (g));
        toneL.setCutoff (1500.0f + s.tone * 16000.0f, sr); toneR.a = toneL.a;
        auto nl = [&] (float x) { return fastTanh (x * g + b) - fastTanh (b); };
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            const float yl = toneL.process (dcL.process (osL.process (L[i], nl))) * comp;
            const float yr = toneR.process (dcR.process (osR.process (R[i], nl))) * comp;
            L[i] = lerp (L[i], yl, mix); R[i] = lerp (R[i], yr, mix);
        });
    }
private:
    float sr = 48000.0f;
    Oversampler2x osL, osR;
    DCBlocker dcL, dcR;
    OnePole toneL, toneR;
    Ramp mixRamp;
};

// =====================================================================================  8 Distortion
class Distortion
{
public:
    struct Settings { float mix = 1, drive = 0.4f, tone = 0.5f, outDb = -6; int type = 0; };
    void prepare (float sampleRate) { sr = sampleRate; osL.prepare (sr); osR.prepare (sr); reset(); }
    void reset() { osL.reset(); osR.reset(); dcL.reset(); dcR.reset(); tL.reset(); tR.reset(); }
    static inline float shape (float x, int type) noexcept
    {
        switch (type)
        {
            case 1: return clamp (x, -1.0f, 1.0f);
            case 2: { float y = x; for (int k = 0; k < 4 && (y > 1.0f || y < -1.0f); ++k) y = y > 1.0f ? 2.0f - y : -2.0f - y; return clamp (y, -1.0f, 1.0f); }
            case 3: return fastTanh (std::fabs (x) * 1.2f) * 1.4f - 0.5f;
            case 4: return x > 0 ? fastTanh (x) : fastTanh (x * 0.4f) * 1.3f;
            default: return fastTanh (x);
        }
    }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float g = dbToGain (s.drive * 40.0f);
        const float out = dbToGain (s.outDb);
        tL.lowPass (800.0f + s.tone * s.tone * 17000.0f, 0.7f, sr); tR = tL;
        const int t = s.type;
        auto nl = [&] (float x) { return shape (x * g, t); };
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            const float yl = tL.process (dcL.process (osL.process (L[i], nl))) * out;
            const float yr = tR.process (dcR.process (osR.process (R[i], nl))) * out;
            L[i] = lerp (L[i], yl, mix); R[i] = lerp (R[i], yr, mix);
        });
    }
private:
    float sr = 48000.0f;
    Oversampler2x osL, osR;
    DCBlocker dcL, dcR;
    Biquad tL, tR;
    Ramp mixRamp;
};

// =====================================================================================  9 Bit crusher
class BitCrusher
{
public:
    struct Settings { float mix = 0.6f, bits = 8, rate = 4, jitter = 0; };
    void prepare (float) { reset(); }
    void reset() { holdL = holdR = 0; counter = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float levels = std::pow (2.0f, clamp (s.bits, 1.0f, 16.0f) - 1.0f);
        const float step = std::max (1.0f, s.rate);
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            counter -= 1.0f;
            if (counter <= 0.0f)
            {
                holdL = std::round (L[i] * levels) / levels;
                holdR = std::round (R[i] * levels) / levels;
                counter += step * (1.0f + rng.bi() * s.jitter * 0.5f);
            }
            L[i] = lerp (L[i], holdL, mix); R[i] = lerp (R[i], holdR, mix);
        });
    }
private:
    float holdL = 0, holdR = 0, counter = 0;
    Rng rng { 99 };
    Ramp mixRamp;
};

// =====================================================================================  10 Stutter / buffer shaper
class Stutter
{
public:
    struct Settings
    {
        float mix = 1; int div = 13; int repeats = 4; float gate = 0.8f; int retrigDiv = 3; float random = 0;
        float size = 1; bool reverse = false; float pitchStep = 0; float grain = 0.2f; int pattern = 0;
    };
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        bufLen = (int) (sr * 8.0f);
        bufL.assign ((size_t) bufLen, 0.0f); bufR.assign ((size_t) bufLen, 0.0f);
        reset();
    }
    void reset() { std::fill (bufL.begin(), bufL.end(), 0.0f); std::fill (bufR.begin(), bufR.end(), 0.0f); w = 0; freeBeats = 0; lastPeriod = -1; captureStart = 0; activeLevel = 0; }

    void process (float* L, float* R, int n, const Settings& s, const Transport& tr) noexcept
    {
        const double bpm = tr.bpm > 1.0 ? tr.bpm : 120.0;
        const double spb = (double) sr * 60.0 / bpm;
        const double periodBeats = divisionToBeats (s.retrigDiv);
        const double segBeats0 = divisionToBeats (s.div) * clamp (s.size, 0.05f, 1.0f);
        const bool locked = tr.playing && tr.hasPpq;

        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            const double beat = locked ? tr.ppqAtBlockStart + (double) i / spb : freeBeats;
            if (! locked) freeBeats += 1.0 / spb;

            bufL[(size_t) w] = L[i]; bufR[(size_t) w] = R[i];

            const long period = (long) std::floor (beat / periodBeats);
            const double inPeriod = beat - (double) period * periodBeats;
            if (period != lastPeriod)
            {
                lastPeriod = period;
                captureStart = w;
                periodSeed = (uint32_t) period * 2654435761u;
                skipThisPeriod = rng.uni() < s.random * 0.5f;
            }

            // ---- pattern mapping: beats since capture → (repeat index, position, length, rate)
            double t = inPeriod, start = 0.0;
            bool active = ! skipThisPeriod;
            double rate = 1.0;
            if (s.pattern == 6) { start = periodBeats * 0.5; active = active && t >= start; }
            if (s.pattern == 7) { start = periodBeats * 0.75; active = active && t >= start; }
            double tt = t - start;
            if (tt < 0) tt = 0;
            int rep = 0; double len = segBeats0, pos = tt;
            switch (s.pattern)
            {
                case 1: { // gallop 1, .5, .5
                    const double cyc = segBeats0 * 2.0; const double c = std::fmod (tt, cyc);
                    const int base = (int) (tt / cyc) * 3;
                    if (c < segBeats0) { rep = base; len = segBeats0; pos = c; }
                    else if (c < segBeats0 * 1.5) { rep = base + 1; len = segBeats0 * 0.5; pos = c - segBeats0; }
                    else { rep = base + 2; len = segBeats0 * 0.5; pos = c - segBeats0 * 1.5; }
                    break; }
                case 2: { // build: halve each repeat
                    double acc = 0, l = segBeats0; rep = 0;
                    while (rep < 64 && acc + l <= tt) { acc += l; ++rep; if (rep < 5) l *= 0.5; }
                    len = l; pos = tt - acc; break; }
                case 3: rate = 0.5; len = segBeats0; rep = (int) (tt / len); pos = tt - rep * len; break;
                case 5: len = segBeats0 * 2.0 / 3.0; rep = (int) (tt / len); pos = tt - rep * len; break;
                case 7: len = segBeats0 * 0.5; rep = (int) (tt / len); pos = tt - rep * len; break;
                default: rep = (int) (tt / len); pos = tt - rep * len; break;
            }
            if (rep >= clamp (s.repeats, 1, 16)) active = false;
            if (s.pattern == 4 && active && rep > 0) { Rng r (periodSeed + (uint32_t) rep * 977u); active = r.uni() > 0.4f; }
            if (s.random > 0 && active && rep > 0) { Rng r (periodSeed ^ ((uint32_t) rep * 7919u)); if (r.uni() < s.random * 0.3f) active = false; }

            // gate and grain window
            const double frac = len > 0 ? pos / len : 0.0;
            float env = 1.0f;
            const float fadeFrac = clamp (s.grain * 0.25f, 0.004f, 0.25f);
            if (frac > s.gate) env = 0.0f;
            else
            {
                const float a = clamp ((float) frac / fadeFrac, 0.0f, 1.0f);
                const float b = clamp ((float) (s.gate - frac) / fadeFrac, 0.0f, 1.0f);
                env = std::min (a, b);
            }
            const float targetLevel = active ? 1.0f : 0.0f;
            activeLevel += (targetLevel - activeLevel) * 0.004f;

            float yl = L[i], yr = R[i];
            if (activeLevel > 0.0005f)
            {
                const float pitch = semitonesToRatio (s.pitchStep * (float) rep);
                const double r2 = rate * (double) pitch;
                const double startSamp = (double) captureStart + (start * spb) - (double) 0.0;
                double off = pos * spb * r2;
                if (s.reverse && rep > 0) off = (len * spb - pos * spb) * r2;
                double rp = startSamp + off;
                const double newest = (double) w;
                // never read in front of the write head
                double ahead = rp - newest; while (ahead > (double) bufLen * 0.5) ahead -= (double) bufLen; while (ahead < -(double) bufLen * 0.5) ahead += (double) bufLen;
                float sl, sr2;
                if (rep == 0 && ahead >= -1.0) { sl = L[i]; sr2 = R[i]; }
                else { read (rp, sl, sr2); }
                const float wet = env;
                const float gl = sl * wet, gr = sr2 * wet;
                yl = lerp (L[i], gl, activeLevel);
                yr = lerp (R[i], gr, activeLevel);
            }
            if (++w >= bufLen) w = 0;
            L[i] = lerp (L[i], yl, mix); R[i] = lerp (R[i], yr, mix);
        });
    }

private:
    inline void read (double p, float& l, float& r) const noexcept
    {
        p = std::fmod (p, (double) bufLen); if (p < 0) p += (double) bufLen;
        const int i0 = (int) p; const float f = (float) (p - i0);
        const int i1 = (i0 + 1) % bufLen;
        l = lerp (bufL[(size_t) i0], bufL[(size_t) i1], f);
        r = lerp (bufR[(size_t) i0], bufR[(size_t) i1], f);
    }
    float sr = 48000.0f;
    std::vector<float> bufL, bufR;
    int bufLen = 1, w = 0, captureStart = 0;
    double freeBeats = 0;
    long lastPeriod = -1;
    uint32_t periodSeed = 1;
    bool skipThisPeriod = false;
    float activeLevel = 0;
    Rng rng { 4242 };
    Ramp mixRamp;
};

// =====================================================================================  11 Glitch
class Glitch
{
public:
    struct Settings { float mix = 1; int div = 13; float chance = 0.35f, reverse = 0.3f, pitch = 0.3f, stop = 0.15f; };
    void prepare (float sampleRate)
    {
        sr = sampleRate; bufLen = (int) (sr * 6.0f);
        bufL.assign ((size_t) bufLen, 0.0f); bufR.assign ((size_t) bufLen, 0.0f);
        reset();
    }
    void reset() { std::fill (bufL.begin(), bufL.end(), 0.0f); std::fill (bufR.begin(), bufR.end(), 0.0f); w = 0; freeBeats = 0; lastSlice = -1; action = 0; level = 0; }
    void process (float* L, float* R, int n, const Settings& s, const Transport& tr) noexcept
    {
        const double bpm = tr.bpm > 1.0 ? tr.bpm : 120.0;
        const double spb = (double) sr * 60.0 / bpm;
        const double sliceBeats = divisionToBeats (s.div);
        const double sliceSamples = std::min ((double) bufLen * 0.4, sliceBeats * spb);
        const bool locked = tr.playing && tr.hasPpq;
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            const double beat = locked ? tr.ppqAtBlockStart + (double) i / spb : freeBeats;
            if (! locked) freeBeats += 1.0 / spb;
            bufL[(size_t) w] = L[i]; bufR[(size_t) w] = R[i];
            const long slice = (long) std::floor (beat / sliceBeats);
            const double inSlice = (beat - (double) slice * sliceBeats) * spb; // samples
            if (slice != lastSlice)
            {
                lastSlice = slice;
                sliceStart = w;
                action = 0;
                if (rng.uni() < s.chance)
                {
                    const float total = s.reverse + s.pitch + s.stop + 0.4f;
                    float r = rng.uni() * total;
                    if ((r -= s.reverse) < 0) action = 1;        // reverse previous slice
                    else if ((r -= s.pitch) < 0) action = 2;     // pitch jump repeat
                    else if ((r -= s.stop) < 0) action = 3;      // tape stop
                    else action = 4;                              // repeat previous slice
                    static const float jumps[5] = { 12, -12, 7, -5, 19 };
                    jump = semitonesToRatio (jumps[rng.range (5)]);
                }
            }
            const float target = action != 0 ? 1.0f : 0.0f;
            level += (target - level) * 0.01f;
            float yl = L[i], yr = R[i];
            if (level > 0.0005f)
            {
                double rp;
                const double prevStart = (double) sliceStart - sliceSamples;
                switch (action)
                {
                    case 1: rp = (double) sliceStart - inSlice - 1.0; break;
                    case 2: rp = prevStart + std::fmod (inSlice * (double) jump, sliceSamples); break;
                    case 3: rp = prevStart + inSlice - inSlice * inSlice / (2.0 * sliceSamples); break; // speed 1 → 0
                    case 4: rp = prevStart + inSlice; break;
                    default: rp = (double) w; break;
                }
                float sl, sr2; read (rp, sl, sr2);
                float edge = clamp ((float) std::min (inSlice, sliceSamples - inSlice) / 96.0f, 0.0f, 1.0f);
                if (action == 3) edge *= (float) clamp (1.0 - inSlice / sliceSamples, 0.0, 1.0);
                yl = lerp (L[i], sl * edge, level); yr = lerp (R[i], sr2 * edge, level);
            }
            if (++w >= bufLen) w = 0;
            L[i] = lerp (L[i], yl, mix); R[i] = lerp (R[i], yr, mix);
        });
    }
private:
    inline void read (double p, float& l, float& r) const noexcept
    {
        p = std::fmod (p, (double) bufLen); if (p < 0) p += (double) bufLen;
        const int i0 = (int) p; const float f = (float) (p - i0); const int i1 = (i0 + 1) % bufLen;
        l = lerp (bufL[(size_t) i0], bufL[(size_t) i1], f); r = lerp (bufR[(size_t) i0], bufR[(size_t) i1], f);
    }
    float sr = 48000.0f;
    std::vector<float> bufL, bufR;
    int bufLen = 1, w = 0, sliceStart = 0, action = 0;
    double freeBeats = 0; long lastSlice = -1;
    float level = 0, jump = 1;
    Rng rng { 1234 };
    Ramp mixRamp;
};

// =====================================================================================  12 Analog drift
class DriftFx
{
public:
    struct Settings { float mix = 1, depth = 0.3f, rate = 0.4f, noise = 0; };
    void prepare (float sampleRate) { sr = sampleRate; dl.prepare ((int) (sr * 0.05f)); dr.prepare ((int) (sr * 0.05f)); reset(); }
    void reset() { dl.clear(); dr.clear(); ph = 0; rnd.z = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        rnd.setCutoff (s.rate * 0.7f + 0.05f, sr);
        const float base = 0.008f * sr;
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            ph += s.rate / sr; if (ph >= 1.0f) ph -= 1.0f;
            const float m = (0.6f * std::sin (kTwoPi * ph) + 2.5f * rnd.process (rng.bi())) * s.depth * 0.004f * sr;
            dl.push (L[i]); dr.push (R[i]);
            float yl = dl.read (base + m), yr = dr.read (base + m * 0.9f);
            if (s.noise > 0) { const float h = pink.process (rng.bi()) * s.noise * 0.004f; yl += h; yr += h * 0.8f; }
            L[i] = lerp (L[i], yl, mix); R[i] = lerp (R[i], yr, mix);
        });
    }
private:
    float sr = 48000.0f, ph = 0;
    DelayLine dl, dr;
    OnePole rnd;
    PinkFilter pink;
    Rng rng { 555 };
    Ramp mixRamp;
};

// =====================================================================================  13 Stereo widener
class Widener
{
public:
    struct Settings { float width = 1.15f, haasMs = 0, monoLo = 120; };
    void prepare (float sampleRate) { sr = sampleRate; haas.prepare ((int) (sr * 0.03f)); reset(); }
    void reset() { haas.clear(); lp.reset(); }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        lp.lowPass (s.monoLo, 0.7f, sr);
        const float hd = std::max (2.0f, s.haasMs * 0.001f * sr);
        widthRamp.run (s.width, n, [&] (int i, float wdt)
        {
            float l = L[i], r = R[i];
            if (s.haasMs > 0.05f) { haas.push (r); r = lerp (r, haas.read (hd), clamp (s.haasMs / 5.0f, 0.0f, 1.0f)); }
            const float mid = 0.5f * (l + r);
            float side = 0.5f * (l - r);
            side = side - lp.process (side); // keep bass mono
            side *= wdt;
            L[i] = mid + side; R[i] = mid - side;
        });
    }
private:
    float sr = 48000.0f;
    DelayLine haas;
    Biquad lp;
    Ramp widthRamp;
};

// =====================================================================================  14 EQ
class Equalizer
{
public:
    struct Settings { float lowG = 0, lowF = 150, midG = 0, midF = 1200, midQ = 0.9f, highG = 0, highF = 6000, loCut = 20, hiCut = 20000; };
    void prepare (float sampleRate) { sr = sampleRate; reset(); }
    void reset() { for (auto& c : ch) for (auto& b : c) b.reset(); }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        Biquad proto[5];
        proto[0].highPass (s.loCut, 0.707f, sr);
        proto[1].lowShelf (s.lowF, s.lowG, sr);
        proto[2].peak (s.midF, s.midQ, s.midG, sr);
        proto[3].highShelf (s.highF, s.highG, sr);
        proto[4].lowPass (s.hiCut, 0.707f, sr);
        const bool use[5] = { s.loCut > 21.0f, std::fabs (s.lowG) > 0.05f, std::fabs (s.midG) > 0.05f, std::fabs (s.highG) > 0.05f, s.hiCut < 19900.0f };
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 5; ++k)
            { const float z1 = ch[c][k].z1, z2 = ch[c][k].z2; ch[c][k] = proto[k]; ch[c][k].z1 = z1; ch[c][k].z2 = z2; }
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            for (int k = 0; k < 5; ++k) if (use[k]) { l = ch[0][k].process (l); r = ch[1][k].process (r); }
            L[i] = l; R[i] = r;
        }
    }
private:
    float sr = 48000.0f;
    Biquad ch[2][5];
};

// =====================================================================================  15 Compressor
class Compressor
{
public:
    struct Settings { float mix = 1, thresh = -14, ratio = 3, attackMs = 8, releaseMs = 150, makeup = 3, knee = 6; };
    void prepare (float sampleRate) { sr = sampleRate; reset(); }
    void reset() { env = 0; gr = 0; }
    float getGainReductionDb() const noexcept { return gr; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float at = std::exp (-1.0f / (std::max (0.05f, s.attackMs) * 0.001f * sr));
        const float rt = std::exp (-1.0f / (std::max (5.0f, s.releaseMs) * 0.001f * sr));
        const float mk = dbToGain (s.makeup);
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            const float x = std::max (std::fabs (L[i]), std::fabs (R[i]));
            const float xd = gainToDb (x);
            // soft-knee gain computer
            float over = xd - s.thresh, red = 0.0f;
            const float k = std::max (0.01f, s.knee);
            if (over > k * 0.5f) red = over * (1.0f - 1.0f / s.ratio);
            else if (over > -k * 0.5f) { const float o = over + k * 0.5f; red = (1.0f - 1.0f / s.ratio) * o * o / (2.0f * k); }
            env = red > env ? at * env + (1.0f - at) * red : rt * env + (1.0f - rt) * red;
            gr = env;
            const float g = dbToGain (-env) * mk;
            L[i] = lerp (L[i], L[i] * g, mix); R[i] = lerp (R[i], R[i] * g, mix);
        });
    }
private:
    float sr = 48000.0f, env = 0, gr = 0;
    Ramp mixRamp;
};

// =====================================================================================  16 Granular texture
class GranularFx
{
public:
    struct Settings { float mix = 0.4f, sizeMs = 80, density = 12, pitchSt = 0, spray = 0.4f, fb = 0.2f; bool freeze = false; };
    static constexpr int kGrains = 32;
    void prepare (float sampleRate)
    {
        sr = sampleRate; bufLen = (int) (sr * 2.5f);
        bufL.assign ((size_t) bufLen, 0.0f); bufR.assign ((size_t) bufLen, 0.0f);
        reset();
    }
    void reset() { std::fill (bufL.begin(), bufL.end(), 0.0f); std::fill (bufR.begin(), bufR.end(), 0.0f); w = 0; timer = 0; for (auto& g : grains) g.active = false; fbL = fbR = 0; }
    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        const float size = clamp (s.sizeMs, 5.0f, 500.0f) * 0.001f * sr;
        const float interval = sr / clamp (s.density, 0.5f, 80.0f);
        const float rate = semitonesToRatio (s.pitchSt);
        mixRamp.run (s.mix, n, [&] (int i, float mix)
        {
            if (! s.freeze)
            {
                bufL[(size_t) w] = L[i] + fbL * s.fb;
                bufR[(size_t) w] = R[i] + fbR * s.fb;
                if (++w >= bufLen) w = 0;
            }
            timer -= 1.0f;
            if (timer <= 0.0f)
            {
                timer += interval * (0.7f + 0.6f * rng.uni());
                for (auto& g : grains)
                    if (! g.active)
                    {
                        g.active = true; g.len = (int) (size * (0.8f + 0.4f * rng.uni())); g.age = 0;
                        const float back = size * rate + 64.0f + rng.uni() * s.spray * sr * 1.0f;
                        g.pos = (double) w - (double) back;
                        g.rate = rate * (1.0f + rng.bi() * s.spray * 0.01f);
                        g.pan = rng.bi() * 0.8f;
                        break;
                    }
            }
            float ol = 0, orr = 0;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                const float ph = (float) g.age / (float) g.len;
                const float win = 0.5f - 0.5f * std::cos (kTwoPi * ph);
                double p = std::fmod (g.pos, (double) bufLen); if (p < 0) p += (double) bufLen;
                const int i0 = (int) p; const float f = (float) (p - i0); const int i1 = (i0 + 1) % bufLen;
                const float sl = lerp (bufL[(size_t) i0], bufL[(size_t) i1], f), sr2 = lerp (bufR[(size_t) i0], bufR[(size_t) i1], f);
                ol += sl * win * (1.0f - std::max (0.0f, g.pan)); orr += sr2 * win * (1.0f + std::min (0.0f, g.pan));
                g.pos += g.rate;
                if (++g.age >= g.len) g.active = false;
            }
            const float norm = 1.0f / std::sqrt (std::max (1.0f, clamp (s.density, 0.5f, 80.0f) * clamp (s.sizeMs, 5.0f, 500.0f) * 0.001f));
            ol *= norm; orr *= norm;
            fbL = fastTanh (ol); fbR = fastTanh (orr);
            L[i] = L[i] * (1.0f - mix * 0.5f) + ol * mix; R[i] = R[i] * (1.0f - mix * 0.5f) + orr * mix;
        });
    }
private:
    struct G { bool active = false; double pos = 0; float rate = 1, pan = 0; int len = 1, age = 0; } grains[kGrains];
    float sr = 48000.0f, timer = 0, fbL = 0, fbR = 0;
    std::vector<float> bufL, bufR;
    int bufLen = 1, w = 0;
    Rng rng { 31337 };
    Ramp mixRamp;
};

} // namespace vox
