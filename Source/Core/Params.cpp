#include "Params.h"
#include <cstring>

namespace vox
{
namespace choices
{
const char* const filterTypes[]   = { "LP 12", "LP 24", "LP 36", "High Pass", "Band Pass", "Notch", "Ladder",
                                      "State Variable", "Formant", "Vocal Resonator", nullptr };
const char* const filterRouting[] = { "Own Filter", "Bypass", "Use Filter 1", nullptr };
const char* const osc1Waves[]     = { "Sine", "Triangle", "Saw", "Square", "Pulse", "Variable", nullptr };
const char* const oscWaves[]      = { "Sine", "Triangle", "Saw", "Square", nullptr };
const char* const noiseTypes[]    = { "White", "Pink", nullptr };
const char* const subOct[]        = { "-1 Oct", "-2 Oct", nullptr };
const char* const sampleSets[]    = { "Female Ah", "Female Oh", "Female Oo", "Female Ee", "Female Uh",
                                      "Male Ah", "Male Oh", "Male Oo", "Male Ee", "Male Uh",
                                      "Mixed Choir", "Female Choir", "Male Choir", "Solo Vocal", "Breath",
                                      "Whisper", "Vocal Texture", "Cinematic Choir", "Ethereal Pad", "Experimental",
                                      "User Slot 1", "User Slot 2", nullptr };
const char* const sampleModes[]   = { "Classic", "Granular", "Formant Lock", nullptr };
const char* const formantSources[]= { "Glottal", "Bright Saw", "Hollow Pulse", nullptr };
const char* const lfoWaves[]      = { "Sine", "Triangle", "Saw", "Reverse Saw", "Square", "Sample & Hold",
                                      "Random", "Custom Steps", nullptr };
const char* const divisions[]     = { "8 Bars", "4 Bars", "2 Bars", "1 Bar", "1/2", "1/2T", "1/4.", "1/4", "1/4T",
                                      "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T", "1/32", "1/32T", "1/64", nullptr };
const char* const modSources[]    = { "None", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "Env 1 (Filter)", "Env 2", "Env 3",
                                      "Velocity", "Aftertouch", "Poly AT", "Mod Wheel", "Pitch Bend", "Expression",
                                      "Random", "Key Track", "Env Follower", "Step Seq", "MPE Timbre", "Macro Ooze",
                                      "Macro Motion", nullptr };
const char* const modDests[]      = { "None", "Pitch", "Osc1 Pitch", "Osc2 Pitch", "Pulse Width", "Osc Mix",
                                      "Filter Cutoff", "Resonance", "Formant Freq", "Formant Morph X", "Formant Morph Y",
                                      "Sample Position", "Sample Pitch", "Grain Density", "Pan", "Stereo Width",
                                      "Volume", "E1 Volume", "E2 Volume", "E3 Volume", "Breath", "Filter Drive",
                                      "Grain Size", "Master Cutoff", "Distortion", "Delay Time", "Delay Feedback",
                                      "Reverb Mix", "Chorus Depth", "Stutter Mix", "Crush Amount", "FX Send All", nullptr };
const char* const polarity[]      = { "Bipolar", "Unipolar", nullptr };
const char* const curves[]        = { "Linear", "Exponential", "Logarithmic", "S-Curve", "Stepped", nullptr };
const char* const playModes[]     = { "Poly", "Mono", "Legato", "Unison", nullptr };
const char* const glideModes[]    = { "Always", "Legato Only", nullptr };
const char* const arpModes[]      = { "Up", "Down", "Up/Down", "Random", "As Played", "Chord", "Octave", nullptr };
const char* const arpVelModes[]   = { "As Played", "Fixed", "Accent", nullptr };
const char* const reverbTypes[]   = { "Room", "Hall", "Plate", "Ambient", nullptr };
const char* const distTypes[]     = { "Soft Clip", "Hard Clip", "Wavefold", "Rectify", "Asymmetric", nullptr };
const char* const phaserStages[]  = { "4", "6", "8", "12", nullptr };
const char* const stutterPatterns[] = { "Straight", "Gallop", "Build", "Half Time", "Random Gate", "Triplet Roll",
                                        "Off-Beat", "Fill", nullptr };
const char* const fxRouting[]     = { "Serial", "Parallel", nullptr };
const char* const fxNames[]       = { "Reverb", "Stereo Delay", "Tape Delay", "Chorus", "Flanger", "Phaser",
                                      "Saturation", "Distortion", "Bit Crusher", "Stutter", "Glitch", "Drift",
                                      "Widener", "EQ", "Compressor", "Granular", nullptr };
const char* const masterFilterTypes[] = { "LP 12", "LP 24", "High Pass", "Band Pass", "Notch", "Ladder", nullptr };
} // namespace choices

static const ParamDef kTable[] = {
#define X(e, id, name, kind, mn, mx, df, ctr, ch, unit, grp) \
    { id, name, PKind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ctr), ch, unit, grp },
    VOX_PARAM_LIST
#undef X
};

static_assert (sizeof (kTable) / sizeof (kTable[0]) == (size_t) NumParams, "param table mismatch");

const ParamDef& paramDef (int index) noexcept { return kTable[index]; }

int findParam (const char* id) noexcept
{
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (kTable[i].id, id) == 0)
            return i;
    return -1;
}

int numChoices (const ParamDef& d) noexcept
{
    if (d.choices == nullptr) return 0;
    int n = 0;
    while (d.choices[n] != nullptr) ++n;
    return n;
}

double divisionToBeats (int i) noexcept
{
    static const double beats[kNumDivisions] = { 32.0, 16.0, 8.0, 4.0, 2.0, 4.0 / 3.0, 1.5, 1.0, 2.0 / 3.0,
                                                 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0, 0.0625 };
    if (i < 0) i = 0;
    if (i >= kNumDivisions) i = kNumDivisions - 1;
    return beats[i];
}
} // namespace vox
