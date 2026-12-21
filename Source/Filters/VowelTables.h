// VOXERA – vowel formant data (published acoustic-phonetics averages, bass/tenor/alto/soprano)
#pragma once
#include "../DSP/Common.h"

namespace vox
{
struct FormantSet
{
    float freq[5];
    float bw[5];
    float gain[5]; // linear
};

namespace vowel_data
{
// [voiceType][vowel][formant]  voiceType: 0 bass, 1 tenor, 2 alto, 3 soprano. vowel: A E I O U
static const float F[4][5][5] = {
    { { 600, 1040, 2250, 2450, 2750 }, { 400, 1620, 2400, 2800, 3100 }, { 250, 1750, 2600, 3050, 3340 },
      { 400, 750, 2400, 2600, 2900 },  { 350, 600, 2400, 2675, 2950 } },
    { { 650, 1080, 2650, 2900, 3250 }, { 400, 1700, 2600, 3200, 3580 }, { 290, 1870, 2800, 3250, 3540 },
      { 400, 800, 2600, 2800, 3000 },  { 350, 600, 2700, 2900, 3300 } },
    { { 800, 1150, 2800, 3500, 4950 }, { 400, 1600, 2700, 3300, 4950 }, { 350, 1700, 2700, 3700, 4950 },
      { 450, 800, 2830, 3500, 4950 },  { 325, 700, 2530, 3500, 4950 } },
    { { 800, 1150, 2900, 3900, 4950 }, { 350, 2000, 2800, 3600, 4950 }, { 270, 2140, 2950, 3900, 4950 },
      { 450, 800, 2830, 3800, 4950 },  { 325, 700, 2700, 3800, 4950 } } };
static const float B[4][5][5] = {
    { { 60, 70, 110, 120, 130 }, { 40, 80, 100, 120, 120 }, { 60, 90, 100, 120, 120 }, { 40, 80, 100, 120, 120 }, { 40, 80, 100, 120, 120 } },
    { { 80, 90, 120, 130, 140 }, { 70, 80, 100, 120, 120 }, { 40, 90, 100, 120, 120 }, { 40, 80, 100, 120, 120 }, { 40, 60, 100, 120, 120 } },
    { { 80, 90, 120, 130, 140 }, { 60, 80, 120, 150, 200 }, { 50, 100, 120, 150, 200 }, { 70, 80, 100, 130, 135 }, { 50, 60, 170, 180, 200 } },
    { { 80, 90, 120, 130, 140 }, { 60, 100, 120, 150, 200 }, { 60, 90, 100, 120, 120 }, { 40, 80, 100, 120, 120 }, { 50, 60, 170, 180, 200 } } };
static const float G[4][5][5] = { // dB
    { { 0, -7, -9, -9, -20 }, { 0, -12, -9, -12, -18 }, { 0, -30, -16, -22, -28 }, { 0, -11, -21, -20, -40 }, { 0, -20, -32, -28, -36 } },
    { { 0, -6, -7, -8, -22 }, { 0, -14, -12, -14, -20 }, { 0, -15, -18, -20, -30 }, { 0, -10, -12, -12, -26 }, { 0, -20, -17, -14, -26 } },
    { { 0, -4, -20, -36, -60 }, { 0, -24, -30, -35, -60 }, { 0, -20, -30, -36, -60 }, { 0, -9, -16, -28, -55 }, { 0, -12, -30, -40, -64 } },
    { { 0, -6, -32, -20, -50 }, { 0, -20, -15, -40, -56 }, { 0, -12, -26, -26, -44 }, { 0, -11, -22, -22, -50 }, { 0, -16, -35, -40, -60 } } };
} // namespace vowel_data

/** Interpolated vowel lookup.
    x in [0,1] walks A→E→I→O→U, y in [0,1] walks bass→tenor→alto→soprano. Frequencies interpolate in log domain. */
inline FormantSet vowelAt (float x, float y) noexcept
{
    using namespace vowel_data;
    x = clamp (x, 0.0f, 1.0f) * 4.0f;
    y = clamp (y, 0.0f, 1.0f) * 3.0f;
    const int vx = std::min (3, (int) x), vy = std::min (2, (int) y);
    const float fx = x - (float) vx, fy = y - (float) vy;
    FormantSet out {};
    for (int k = 0; k < 5; ++k)
    {
        auto bil = [&] (const float (&T)[4][5][5], bool logDomain)
        {
            float a = T[vy][vx][k], b = T[vy][vx + 1][k], c = T[vy + 1][vx][k], d = T[vy + 1][vx + 1][k];
            if (logDomain) { a = std::log (a); b = std::log (b); c = std::log (c); d = std::log (d); }
            const float v = lerp (lerp (a, b, fx), lerp (c, d, fx), fy);
            return logDomain ? std::exp (v) : v;
        };
        out.freq[k] = bil (F, true);
        out.bw[k]   = bil (B, true);
        out.gain[k] = dbToGain (bil (G, false));
    }
    return out;
}
} // namespace vox
