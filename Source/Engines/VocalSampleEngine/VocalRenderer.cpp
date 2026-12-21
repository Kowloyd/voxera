#include "VocalRenderer.h"
#include "../../Filters/Filters.h"
#include "../../Core/Params.h"

namespace vox
{
namespace
{
struct CategoryDef
{
    int vowelA, vowelB;  // vowel indices 0..4 = A E I O U
    float vowelMix;      // blend A→B
    float voiceY;        // 0 bass .. 1 soprano
    int ensemble;        // number of singers
    float femaleOctaveShare; // fraction of singers that are female an octave up (mixed choirs)
    float breath;        // aspiration
    bool noiseOnly;      // whisper / breath
    float vibrato;       // semitone depth
    float detuneCents;
    int lowRoot, highRoot;
    float attackSec;
    float morph;         // amount of slow vowel motion
    bool experimental;
    float octaveUpShare; // ethereal shimmer
};

// Order must match choices::sampleSets (first 20 entries)
const CategoryDef kCats[kNumFactorySets] = {
    // vA vB mix   Y     ens  fem   breath noise  vib    det   lo  hi  att    morph exp   octUp
    { 0, 0, 0.0f, 0.82f, 1, 0.0f, 0.10f, false, 0.22f, 0.0f, 55, 79, 0.06f, 0.0f, false, 0.0f }, // Female Ah
    { 3, 3, 0.0f, 0.82f, 1, 0.0f, 0.10f, false, 0.22f, 0.0f, 55, 79, 0.06f, 0.0f, false, 0.0f }, // Female Oh
    { 4, 4, 0.0f, 0.82f, 1, 0.0f, 0.12f, false, 0.20f, 0.0f, 55, 79, 0.07f, 0.0f, false, 0.0f }, // Female Oo
    { 2, 2, 0.0f, 0.85f, 1, 0.0f, 0.10f, false, 0.22f, 0.0f, 55, 79, 0.05f, 0.0f, false, 0.0f }, // Female Ee
    { 0, 3, 0.5f, 0.80f, 1, 0.0f, 0.12f, false, 0.18f, 0.0f, 55, 79, 0.06f, 0.0f, false, 0.0f }, // Female Uh
    { 0, 0, 0.0f, 0.15f, 1, 0.0f, 0.08f, false, 0.20f, 0.0f, 36, 62, 0.06f, 0.0f, false, 0.0f }, // Male Ah
    { 3, 3, 0.0f, 0.15f, 1, 0.0f, 0.08f, false, 0.20f, 0.0f, 36, 62, 0.06f, 0.0f, false, 0.0f }, // Male Oh
    { 4, 4, 0.0f, 0.15f, 1, 0.0f, 0.10f, false, 0.18f, 0.0f, 36, 62, 0.07f, 0.0f, false, 0.0f }, // Male Oo
    { 2, 2, 0.0f, 0.20f, 1, 0.0f, 0.08f, false, 0.20f, 0.0f, 36, 62, 0.05f, 0.0f, false, 0.0f }, // Male Ee
    { 0, 3, 0.5f, 0.15f, 1, 0.0f, 0.10f, false, 0.16f, 0.0f, 36, 62, 0.06f, 0.0f, false, 0.0f }, // Male Uh
    { 0, 3, 0.4f, 0.25f, 8, 0.5f, 0.14f, false, 0.14f, 14.0f, 40, 72, 0.18f, 0.0f, false, 0.0f }, // Mixed Choir
    { 0, 0, 0.0f, 0.80f, 6, 0.0f, 0.14f, false, 0.14f, 12.0f, 52, 79, 0.15f, 0.0f, false, 0.0f }, // Female Choir
    { 3, 3, 0.0f, 0.20f, 6, 0.0f, 0.12f, false, 0.14f, 12.0f, 36, 64, 0.15f, 0.0f, false, 0.0f }, // Male Choir
    { 0, 1, 0.2f, 0.70f, 1, 0.0f, 0.09f, false, 0.42f, 0.0f, 50, 76, 0.05f, 0.0f, false, 0.0f }, // Solo Vocal
    { 0, 3, 0.5f, 0.50f, 1, 0.0f, 1.00f, true,  0.00f, 0.0f, 60, 60, 0.20f, 0.3f, false, 0.0f }, // Breath
    { 0, 2, 0.0f, 0.60f, 1, 0.0f, 1.00f, true,  0.00f, 0.0f, 60, 60, 0.08f, 1.0f, false, 0.0f }, // Whisper
    { 0, 4, 0.0f, 0.60f, 3, 0.0f, 0.30f, false, 0.12f, 9.0f, 45, 74, 0.25f, 1.0f, false, 0.0f }, // Vocal Texture
    { 3, 0, 0.3f, 0.30f, 10, 0.5f, 0.16f, false, 0.12f, 16.0f, 36, 70, 0.45f, 0.15f, false, 0.0f }, // Cinematic Choir
    { 4, 4, 0.0f, 0.85f, 6, 0.0f, 0.25f, false, 0.12f, 10.0f, 52, 80, 0.50f, 0.2f, false, 0.35f }, // Ethereal Pad
    { 0, 2, 0.0f, 0.50f, 2, 0.0f, 0.20f, false, 0.25f, 25.0f, 40, 72, 0.04f, 1.0f, true,  0.0f }, // Experimental
};

FormantSet blendVowels (int a, int b, float mix, float y)
{
    const FormantSet A = vowelAt ((float) a * 0.25f, y), B = vowelAt ((float) b * 0.25f, y);
    FormantSet r {};
    for (int k = 0; k < 5; ++k)
    {
        r.freq[k] = std::exp (lerp (std::log (A.freq[k]), std::log (B.freq[k]), mix));
        r.bw[k]   = lerp (A.bw[k], B.bw[k], mix);
        r.gain[k] = lerp (A.gain[k], B.gain[k], mix);
    }
    return r;
}

FormantSet moveVowel (const CategoryDef&, float x01, float y)
{
    // morph walks the whole vowel path; x01 in [0,1]
    return vowelAt (x01, y);
}

/** One singer rendered at 2x oversampling into the accumulators. */
void renderSinger (const CategoryDef& c, int singer, float noteHz, float velocityBright, uint32_t seed,
                   double osRate, int osLen, std::vector<float>& accL, std::vector<float>& accR, float panPos,
                   float yOverride)
{
    Rng rng (seed * 2654435761u + (uint32_t) singer * 40503u + 17u);
    const float sr = (float) osRate;
    const float det = c.detuneCents > 0 ? rng.bi() * c.detuneCents : 0.0f;
    const float f0 = noteHz * semitonesToRatio (det / 100.0f);
    const float formantScale = 1.0f + rng.bi() * (c.ensemble > 1 ? 0.045f : 0.015f);
    const float vibRate = 4.8f + rng.uni() * 1.1f;
    const float vibPhase0 = rng.uni();
    const int startDelay = c.ensemble > 1 ? (int) (rng.uni() * 0.045f * sr) : 0;

    FormantBank tract;
    FormantSet base = blendVowels (c.vowelA, c.vowelB, c.vowelMix, yOverride);
    tract.set (base, formantScale, c.noiseOnly ? 1.8f : 1.0f, 0.5f, sr);

    OnePole tilt; tilt.setCutoff (1500.0f + 5000.0f * velocityBright, sr);
    OnePole jitterLp; jitterLp.setCutoff (18.0f, sr);
    OnePole shimmerLp; shimmerLp.setCutoff (25.0f, sr);
    OnePole driftLp; driftLp.setCutoff (0.6f, sr);
    PinkFilter pink;
    Biquad breathHp; breathHp.highPass (600.0f, 0.7f, sr);

    const float oq = 0.72f - 0.22f * velocityBright; // open quotient: pressed (bright) = shorter
    float phase = rng.uni();
    int periodCount = 0;
    float morphPhase = rng.uni();
    const float morphRate = 0.07f + rng.uni() * 0.08f;
    const float gainL = std::sqrt (0.5f * (1.0f - panPos)), gainR = std::sqrt (0.5f * (1.0f + panPos));
    const float attack = std::max (0.005f, c.attackSec * (0.8f + 0.4f * rng.uni()));

    int updateCounter = 0;
    for (int n = startDelay; n < osLen; ++n)
    {
        const float t = (float) (n - startDelay) / sr;

        // ---- pitch contour: scoop, vibrato with delayed onset, jitter, slow drift
        const float scoop = -0.35f * std::exp (-t / 0.06f);
        const float vibAmt = c.vibrato * clamp ((t - 0.3f) / 0.5f, 0.0f, 1.0f);
        const float vib = vibAmt * std::sin (kTwoPi * (vibPhase0 + vibRate * t));
        const float jit = jitterLp.process (rng.bi()) * 0.6f;   // ≈ ±0.3 % after smoothing
        const float drift = driftLp.process (rng.bi()) * 8.0f;  // a few cents
        const float st = scoop + vib + jit * 0.08f + drift * 0.01f;
        const float hz = f0 * semitonesToRatio (st);

        // ---- vowel motion (textures / whispers / experimental)
        if (c.morph > 0.0f && (++updateCounter & 63) == 0)
        {
            morphPhase += morphRate * 64.0f / sr;
            float x01;
            if (c.experimental) x01 = 0.5f + 0.5f * std::sin (kTwoPi * morphPhase * 3.0f) * c.morph;
            else x01 = clamp ((float) (c.vowelA) * 0.25f + c.morph * 0.5f * (0.5f + 0.5f * std::sin (kTwoPi * morphPhase)), 0.0f, 1.0f);
            const float y = c.experimental ? clamp (yOverride + 0.3f * std::sin (kTwoPi * morphPhase * 1.7f), 0.0f, 1.0f) : yOverride;
            tract.set (moveVowel (c, x01, y), formantScale, c.noiseOnly ? 1.8f : 1.0f, 0.5f, sr);
        }

        // ---- glottal source (KLGLOTT88 flow derivative)
        float src = 0.0f, openGate = 0.0f;
        if (! c.noiseOnly)
        {
            const float p = phase;
            if (p < oq)
            {
                const float tt = p / oq;
                src = 2.0f * tt - 3.0f * tt * tt;
                openGate = std::sin (kPi * tt);
            }
            if (c.experimental && (periodCount & 1)) src *= 0.55f; // period doubling (vocal fry)
            phase += hz / sr;
            if (phase >= 1.0f) { phase -= 1.0f; ++periodCount; }
            src = lerp (tilt.process (src), src, 0.35f + 0.5f * velocityBright);
            if (c.experimental) src += 0.25f * src * std::sin (kTwoPi * 1.5f * hz * t);
        }

        // ---- aspiration
        const float white = rng.bi();
        float noise = breathHp.process (pink.process (white) * 2.0f + white * 0.3f);
        const float shimmer = 1.0f + shimmerLp.process (rng.bi()) * 0.6f;
        float exc;
        if (c.noiseOnly)
            exc = noise * (0.8f + 0.2f * std::sin (kTwoPi * 0.7f * t + (float) singer));
        else
            exc = src * shimmer + noise * c.breath * (0.25f + 0.75f * openGate) * (1.3f - 0.6f * velocityBright);

        float y = tract.process (exc);
        if (c.noiseOnly) y = 0.6f * y + 0.05f * noise;

        // ---- amplitude envelope inside the recording
        const float env = clamp (t / attack, 0.0f, 1.0f);
        const float tail = clamp ((float) (osLen - n) / (0.05f * sr), 0.0f, 1.0f);
        y *= env * env * (3.0f - 2.0f * env) * tail;

        accL[(size_t) n] += y * gainL;
        accR[(size_t) n] += y * gainR;
    }
}

SampleZone renderZone (const CategoryDef& c, int root, int lowKey, int highKey, int velLayer, int rr, double sr, uint32_t seed)
{
    const double osRate = sr * 2.0;
    const float lengthSec = c.noiseOnly ? 3.0f : 2.6f;
    const int osLen = (int) (lengthSec * osRate);
    std::vector<float> accL ((size_t) osLen, 0.0f), accR ((size_t) osLen, 0.0f);
    const float noteHz = midiToHz ((float) root);
    const float bright = velLayer == 0 ? 0.2f : 0.85f;

    const int n = c.ensemble;
    for (int s = 0; s < n; ++s)
    {
        float y = c.voiceY;
        float hz = noteHz;
        const bool female = (float) s < (float) n * c.femaleOctaveShare;
        if (female) { y = 0.82f; hz *= 2.0f; }
        const bool octUp = c.octaveUpShare > 0 && (float) s >= (float) n * (1.0f - c.octaveUpShare);
        if (octUp) hz *= 2.0f;
        const float pan = n == 1 ? 0.0f : -0.75f + 1.5f * (float) s / (float) (n - 1);
        std::vector<float> tmpL ((size_t) osLen, 0.0f), tmpR ((size_t) osLen, 0.0f);
        renderSinger (c, s, hz, bright, seed + (uint32_t) (rr * 7919 + velLayer * 104729 + root * 31),
                      osRate, osLen, tmpL, tmpR, pan, clamp (y + (female ? 0.0f : 0.0f), 0.0f, 1.0f));
        const float g = octUp ? 0.45f : 1.0f;
        for (int i = 0; i < osLen; ++i) { accL[(size_t) i] += tmpL[(size_t) i] * g; accR[(size_t) i] += tmpR[(size_t) i] * g; }
    }

    // ---- 2x decimation with two cascaded Butterworth stages
    Biquad aL1, aL2, aR1, aR2;
    for (auto* b : { &aL1, &aR1 }) b->lowPass ((float) (sr * 0.45), 0.5412f, (float) osRate);
    for (auto* b : { &aL2, &aR2 }) b->lowPass ((float) (sr * 0.45), 1.3066f, (float) osRate);
    SampleZone z;
    z.rootKey = root; z.lowKey = lowKey; z.highKey = highKey;
    z.lowVel = velLayer == 0 ? 0 : 85; z.highVel = velLayer == 0 ? 84 : 127;
    z.rrIndex = rr; z.sampleRate = sr;
    z.rootHz = c.noiseOnly ? 0.0f : noteHz;
    const int len = osLen / 2;
    z.left.resize ((size_t) len); z.right.resize ((size_t) len);
    for (int i = 0; i < osLen; ++i)
    {
        const float l = aL2.process (aL1.process (accL[(size_t) i]));
        const float r = aR2.process (aR1.process (accR[(size_t) i]));
        if ((i & 1) == 0 && i / 2 < len) { z.left[(size_t) (i / 2)] = l; z.right[(size_t) (i / 2)] = r; }
    }

    // ---- loudness normalisation (RMS of the sustain region) + peak safety
    double sum = 0; int cnt = 0; float peak = 0;
    for (int i = len / 4; i < len * 3 / 4; ++i) { sum += (double) z.left[(size_t) i] * z.left[(size_t) i] + (double) z.right[(size_t) i] * z.right[(size_t) i]; cnt += 2; }
    for (int i = 0; i < len; ++i) peak = std::max (peak, std::max (std::fabs (z.left[(size_t) i]), std::fabs (z.right[(size_t) i])));
    const float rms = (float) std::sqrt (sum / std::max (1, cnt));
    float g = rms > 1.0e-9f ? dbToGain (velLayer == 0 ? -20.0f : -16.0f) / rms : 1.0f;
    if (peak * g > 0.95f) g = 0.95f / peak;
    for (int i = 0; i < len; ++i) { z.left[(size_t) i] *= g; z.right[(size_t) i] *= g; }
    return z;
}
} // namespace

SampleSetPtr renderFactorySet (int index, double sr)
{
    index = clamp (index, 0, kNumFactorySets - 1);
    const CategoryDef& c = kCats[index];
    auto set = std::make_shared<SampleSet>();
    set->name = choices::sampleSets[index];

    int roots[4];
    int numRoots = 4;
    if (c.lowRoot == c.highRoot) { numRoots = 1; roots[0] = c.lowRoot; }
    else for (int i = 0; i < 4; ++i) roots[i] = c.lowRoot + (int) std::lround ((c.highRoot - c.lowRoot) * i / 3.0);

    for (int r = 0; r < numRoots; ++r)
    {
        const int lo = r == 0 ? 0 : (roots[r - 1] + roots[r]) / 2 + 1;
        const int hi = r == numRoots - 1 ? 127 : (roots[r] + roots[r + 1]) / 2;
        for (int v = 0; v < 2; ++v)
            for (int rr = 0; rr < 2; ++rr)
                set->zones.push_back (renderZone (c, roots[r], lo, hi, v, rr, sr, 0xC0FFEEu + (uint32_t) index * 977u));
    }
    return set;
}

float estimatePitchHz (const std::vector<float>& x, double sr)
{
    const int n = (int) x.size();
    const int win = std::min (4096, n / 2);
    if (win < 512) return 0.0f;
    const int start = (n - win) / 2;
    const int minLag = (int) (sr / 1000.0), maxLag = std::min (win / 2, (int) (sr / 50.0));
    double e0 = 0;
    for (int i = 0; i < win; ++i) e0 += (double) x[(size_t) (start + i)] * x[(size_t) (start + i)];
    if (e0 < 1.0e-8) return 0.0f;
    double best = 0; int bestLag = 0;
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double acc = 0;
        for (int i = 0; i + lag < win; ++i) acc += (double) x[(size_t) (start + i)] * x[(size_t) (start + i + lag)];
        acc /= e0;
        if (acc > best * 1.0001) { best = acc; bestLag = lag; }
    }
    if (best < 0.45 || bestLag == 0) return 0.0f;
    return (float) (sr / bestLag);
}

SampleSetPtr makeUserSet (std::string name, std::vector<float> left, std::vector<float> right, double sr, int rootKeyHint)
{
    auto set = std::make_shared<SampleSet>();
    set->name = std::move (name);
    SampleZone z;
    z.sampleRate = sr;
    const float hz = estimatePitchHz (left, sr);
    int root = rootKeyHint;
    if (root < 0) root = hz > 0 ? (int) std::lround (69.0 + 12.0 * std::log2 (hz / 440.0)) : 60;
    z.rootKey = clamp (root, 0, 127);
    z.rootHz = hz > 0 ? hz : midiToHz ((float) z.rootKey);
    z.left = std::move (left);
    z.right = std::move (right);
    set->zones.push_back (std::move (z));
    return set;
}
} // namespace vox
