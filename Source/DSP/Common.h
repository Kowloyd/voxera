// VOXERA – common DSP helpers (header-only, real-time safe)
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

#if defined(__SSE__) || defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__)
 #include <xmmintrin.h>
 #define VOX_HAS_SSE 1
#endif

namespace vox
{
constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

template <typename T> inline T clamp (T v, T lo, T hi) noexcept { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
inline float dbToGain (float db) noexcept { return db <= -59.9f ? 0.0f : std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) noexcept { return g <= 1.0e-6f ? -120.0f : 20.0f * std::log10 (g); }
inline float midiToHz (float note) noexcept { return 440.0f * std::exp2 ((note - 69.0f) * (1.0f / 12.0f)); }
inline float semitonesToRatio (float st) noexcept { return std::exp2 (st * (1.0f / 12.0f)); }

/** Fast tanh-like soft clipper (Padé), accurate enough for saturation, bounded to ±1. */
inline float fastTanh (float x) noexcept
{
    x = clamp (x, -4.5f, 4.5f);
    const float x2 = x * x;
    const float y = x * (27.0f + x2) / (27.0f + 9.0f * x2);
    return clamp (y, -1.0f, 1.0f);
}

inline float flushDenormal (float v) noexcept { return (std::fabs (v) < 1.0e-15f) ? 0.0f : v; }

/** Scoped flush-to-zero / denormals-are-zero for the audio callback. */
struct ScopedNoDenormals
{
#if VOX_HAS_SSE
    ScopedNoDenormals() noexcept : old (_mm_getcsr()) { _mm_setcsr (old | 0x8040); }
    ~ScopedNoDenormals() noexcept { _mm_setcsr (old); }
    unsigned int old;
#elif defined(__aarch64__)
    ScopedNoDenormals() noexcept
    {
        asm volatile ("mrs %0, fpcr" : "=r"(old));
        uint64_t n = old | (1ull << 24);
        asm volatile ("msr fpcr, %0" : : "r"(n));
    }
    ~ScopedNoDenormals() noexcept { asm volatile ("msr fpcr, %0" : : "r"(old)); }
    uint64_t old;
#else
    ScopedNoDenormals() noexcept {}
#endif
};

/** xorshift32 RNG – deterministic, lock-free, allocation free. */
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    explicit Rng (uint32_t seed = 0x12345678u) noexcept : s (seed ? seed : 0x9E3779B9u) {}
    void seed (uint32_t v) noexcept { s = v ? v : 0x9E3779B9u; }
    inline uint32_t next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    inline float uni() noexcept { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // [0,1)
    inline float bi() noexcept { return uni() * 2.0f - 1.0f; }                              // [-1,1)
    inline int range (int n) noexcept { return n <= 1 ? 0 : (int) (next() % (uint32_t) n); }
};

/** Paul Kellet's economy pink noise filter. */
struct PinkFilter
{
    float b0 = 0, b1 = 0, b2 = 0;
    inline float process (float white) noexcept
    {
        b0 = 0.99765f * b0 + white * 0.0990460f;
        b1 = 0.96300f * b1 + white * 0.2965164f;
        b2 = 0.57000f * b2 + white * 1.0526913f;
        return (b0 + b1 + b2 + white * 0.1848f) * 0.25f;
    }
    void reset() noexcept { b0 = b1 = b2 = 0; }
};

/** Linear ramp smoother for click-free parameter changes. */
struct Smoother
{
    float current = 0, target = 0, step = 0;
    int remaining = 0, rampLen = 64;
    void setRampLength (int samples) noexcept { rampLen = std::max (1, samples); }
    void reset (float v) noexcept { current = target = v; remaining = 0; step = 0; }
    void setTarget (float t) noexcept
    {
        if (t == target) return;
        target = t;
        remaining = rampLen;
        step = (target - current) / (float) rampLen;
    }
    inline float next() noexcept
    {
        if (remaining > 0) { current += step; if (--remaining == 0) current = target; }
        return current;
    }
    inline void skip (int n) noexcept
    {
        if (remaining <= 0) return;
        if (n >= remaining) { current = target; remaining = 0; }
        else { current += step * (float) n; remaining -= n; }
    }
};

/** One-pole lowpass smoothing (for control signals). */
struct OnePole
{
    float z = 0, a = 0.5f;
    void setCoeffFromTime (float seconds, float rate) noexcept
    {
        a = seconds <= 0 ? 1.0f : 1.0f - std::exp (-1.0f / (seconds * rate));
    }
    void setCutoff (float hz, float sr) noexcept { a = 1.0f - std::exp (-kTwoPi * clamp (hz, 1.0f, sr * 0.49f) / sr); }
    inline float process (float x) noexcept { z += a * (x - z); return z; }
};

/** 4-point, 3rd-order Hermite interpolation. */
inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
{
    const float c0 = x0;
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

/** PolyBLEP residual for band-limited discontinuities. t = phase [0,1), dt = phase increment. */
inline float polyBlep (float t, float dt) noexcept
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
/** PolyBLAMP residual (for slope discontinuities, used by the triangle). */
inline float polyBlamp (float t, float dt) noexcept
{
    if (t < dt) { t = t / dt - 1.0f; return -(1.0f / 3.0f) * t * t * t; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt + 1.0f; return (1.0f / 3.0f) * t * t * t; }
    return 0.0f;
}

/** Fractional delay line with power-of-two circular buffer. Memory is allocated in prepare() only. */
class DelayLine
{
public:
    void prepare (int maxSamples)
    {
        int size = 1;
        while (size < maxSamples + 4) size <<= 1;
        if ((int) bufSize != size) { delete[] buf; buf = new float[(size_t) size]; bufSize = (uint32_t) size; }
        mask = bufSize - 1;
        clear();
    }
    ~DelayLine() { delete[] buf; }
    DelayLine() = default;
    DelayLine (const DelayLine&) = delete;
    DelayLine& operator= (const DelayLine&) = delete;

    void clear() noexcept { if (buf) std::fill (buf, buf + bufSize, 0.0f); w = 0; }
    inline void push (float x) noexcept { buf[w] = x; w = (w + 1) & mask; }
    /** read 'delay' samples back from the most recently pushed sample (delay >= 1). */
    inline float read (float delay) const noexcept
    {
        delay = clamp (delay, 2.0f, (float) (bufSize - 4));
        const float rp = (float) w - delay;
        int i = (int) std::floor (rp);
        const float f = rp - (float) i;
        const float a = buf[(uint32_t) (i - 1) & mask], b = buf[(uint32_t) i & mask],
                    c = buf[(uint32_t) (i + 1) & mask], d = buf[(uint32_t) (i + 2) & mask];
        return hermite (a, b, c, d, f);
    }
    inline float readInt (int delay) const noexcept { return buf[(w - (uint32_t) delay) & mask]; }
    int size() const noexcept { return (int) bufSize; }

private:
    float* buf = nullptr;
    uint32_t bufSize = 0, mask = 0, w = 0;
};

} // namespace vox
