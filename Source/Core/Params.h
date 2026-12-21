// VOXERA – Hybrid Vocal Synthesizer
// Parameter table. Single source of truth for DSP, host automation, GUI and presets.
// Pure C++17, no JUCE dependency.
//
// RULES FOR FUTURE VERSIONS (preset/backward compatibility):
//   * Never change or reuse a string ID. Add new parameters at the END of a group or the table.
//   * Presets store values by string ID; missing IDs fall back to the default below.
#pragma once
#include <cstddef>
#include <cstdint>

namespace vox
{
enum class PKind : uint8_t { Float, Int, Bool, Choice };

struct ParamDef
{
    const char* id;
    const char* name;
    PKind kind;
    float minV, maxV, defV;
    float centre;              // skew centre for GUI/host mapping (0 = linear)
    const char* const* choices; // for Choice params (nullptr-terminated)
    const char* unit;
    const char* group;
};

// ---------------------------------------------------------------- choice lists
namespace choices
{
extern const char* const filterTypes[];
extern const char* const filterRouting[];
extern const char* const osc1Waves[];
extern const char* const oscWaves[];
extern const char* const noiseTypes[];
extern const char* const subOct[];
extern const char* const sampleSets[];
extern const char* const sampleModes[];
extern const char* const formantSources[];
extern const char* const lfoWaves[];
extern const char* const divisions[];
extern const char* const modSources[];
extern const char* const modDests[];
extern const char* const polarity[];
extern const char* const curves[];
extern const char* const playModes[];
extern const char* const glideModes[];
extern const char* const arpModes[];
extern const char* const arpVelModes[];
extern const char* const reverbTypes[];
extern const char* const distTypes[];
extern const char* const phaserStages[];
extern const char* const stutterPatterns[];
extern const char* const fxRouting[];
extern const char* const fxNames[];
extern const char* const masterFilterTypes[];
} // namespace choices

constexpr int kNumDivisions = 18;
double divisionToBeats (int index) noexcept;

constexpr int kNumSampleSets   = 22; // 20 factory + 2 user slots
constexpr int kFirstUserSet    = 20;
constexpr int kNumModSlots     = 16;
constexpr int kNumLfos         = 4;
constexpr int kNumSeqSteps     = 16;
constexpr int kNumFx           = 16;
constexpr int kLfoCustomSteps  = 8;

// ---------------------------------------------------------------- X-macro table
// X(Enum, "id", "Name", kind, min, max, def, centre, choices, unit, group)
#define VOX_ENGINE_COMMON(N, ON)                                                                            \
    X(E##N##_On,       "e" #N "_on",      "E" #N " On",            Bool,  0, 1, ON, 0, nullptr, "", "Engine " #N)          \
    X(E##N##_Vol,      "e" #N "_vol",     "E" #N " Volume",        Float, -60, 6, -6, -12, nullptr, "dB", "Engine " #N)   \
    X(E##N##_Pan,      "e" #N "_pan",     "E" #N " Pan",           Float, -1, 1, 0, 0, nullptr, "", "Engine " #N)         \
    X(E##N##_Width,    "e" #N "_width",   "E" #N " Width",         Float, 0, 2, 1, 0, nullptr, "", "Engine " #N)          \
    X(E##N##_Oct,      "e" #N "_oct",     "E" #N " Octave",        Int,   -3, 3, 0, 0, nullptr, "oct", "Engine " #N)      \
    X(E##N##_Semi,     "e" #N "_semi",    "E" #N " Semitone",      Int,   -12, 12, 0, 0, nullptr, "st", "Engine " #N)     \
    X(E##N##_Fine,     "e" #N "_fine",    "E" #N " Fine",          Float, -100, 100, 0, 0, nullptr, "ct", "Engine " #N)   \
    X(E##N##_VelSens,  "e" #N "_vel",     "E" #N " Velocity Sens", Float, 0, 1, 0.6f, 0, nullptr, "", "Engine " #N)       \
    X(E##N##_A,        "e" #N "_a",       "E" #N " Attack",        Float, 0.0005f, 10, 0.005f, 0.5f, nullptr, "s", "Engine " #N) \
    X(E##N##_D,        "e" #N "_d",       "E" #N " Decay",         Float, 0.001f, 10, 0.4f, 0.8f, nullptr, "s", "Engine " #N)    \
    X(E##N##_S,        "e" #N "_s",       "E" #N " Sustain",       Float, 0, 1, 0.8f, 0, nullptr, "", "Engine " #N)               \
    X(E##N##_R,        "e" #N "_r",       "E" #N " Release",       Float, 0.001f, 15, 0.4f, 1.0f, nullptr, "s", "Engine " #N)    \
    X(E##N##_Route,    "e" #N "_route",   "E" #N " Filter Route",  Choice, 0, 2, 0, 0, choices::filterRouting, "", "Engine " #N) \
    X(E##N##_Send,     "e" #N "_send",    "E" #N " FX Send",       Float, 0, 1, 1, 0, nullptr, "", "Engine " #N)                 \
    X(E##N##_FType,    "e" #N "_ftype",   "E" #N " Filter Type",   Choice, 0, 9, 1, 0, choices::filterTypes, "", "Filter " #N)    \
    X(E##N##_Cutoff,   "e" #N "_cutoff",  "E" #N " Cutoff",        Float, 20, 20000, 8000, 1000, nullptr, "Hz", "Filter " #N)    \
    X(E##N##_Reso,     "e" #N "_reso",    "E" #N " Resonance",     Float, 0, 1, 0.15f, 0, nullptr, "", "Filter " #N)             \
    X(E##N##_Drive,    "e" #N "_drive",   "E" #N " Filter Drive",  Float, 0, 1, 0, 0, nullptr, "", "Filter " #N)                 \
    X(E##N##_KeyTrk,   "e" #N "_keytrk",  "E" #N " Key Track",     Float, 0, 1, 0.3f, 0, nullptr, "", "Filter " #N)              \
    X(E##N##_EnvAmt,   "e" #N "_envamt",  "E" #N " Env Amount",    Float, -1, 1, 0.2f, 0, nullptr, "", "Filter " #N)             \
    X(E##N##_VelAmt,   "e" #N "_velamt",  "E" #N " Vel Amount",    Float, -1, 1, 0, 0, nullptr, "", "Filter " #N)                \
    X(E##N##_FMix,     "e" #N "_fmix",    "E" #N " Filter Mix",    Float, 0, 1, 1, 0, nullptr, "", "Filter " #N)                 \
    X(E##N##_FStereo,  "e" #N "_fstereo", "E" #N " Stereo Offset", Float, -1, 1, 0, 0, nullptr, "", "Filter " #N)                \
    X(E##N##_FMorph,   "e" #N "_fmorph",  "E" #N " SVF Morph",     Float, 0, 1, 0, 0, nullptr, "", "Filter " #N)

#define VOX_LFO(N)                                                                                                            \
    X(Lfo##N##_Wave,   "lfo" #N "_wave",  "LFO" #N " Wave",        Choice, 0, 7, 0, 0, choices::lfoWaves, "", "LFO " #N)     \
    X(Lfo##N##_Rate,   "lfo" #N "_rate",  "LFO" #N " Rate",        Float, 0.01f, 40, 2, 2, nullptr, "Hz", "LFO " #N)          \
    X(Lfo##N##_Sync,   "lfo" #N "_sync",  "LFO" #N " Tempo Sync",  Bool,  0, 1, 0, 0, nullptr, "", "LFO " #N)                 \
    X(Lfo##N##_Div,    "lfo" #N "_div",   "LFO" #N " Division",    Choice, 0, 17, 7, 0, choices::divisions, "", "LFO " #N)  \
    X(Lfo##N##_Phase,  "lfo" #N "_phase", "LFO" #N " Phase",       Float, 0, 1, 0, 0, nullptr, "", "LFO " #N)                 \
    X(Lfo##N##_Fade,   "lfo" #N "_fade",  "LFO" #N " Fade In",     Float, 0, 10, 0, 1, nullptr, "s", "LFO " #N)               \
    X(Lfo##N##_Retrig, "lfo" #N "_retrig","LFO" #N " Key Retrigger", Bool, 0, 1, 1, 0, nullptr, "", "LFO " #N)              \
    X(Lfo##N##_OneShot,"lfo" #N "_oneshot","LFO" #N " One Shot",   Bool,  0, 1, 0, 0, nullptr, "", "LFO " #N)                 \
    X(Lfo##N##_Stereo, "lfo" #N "_stereo","LFO" #N " Stereo Phase", Float, 0, 0.5f, 0, 0, nullptr, "", "LFO " #N)             \
    X(Lfo##N##_S1, "lfo" #N "_s1", "LFO" #N " Step 1", Float, -1, 1,  1.0f, 0, nullptr, "", "LFO " #N)   \
    X(Lfo##N##_S2, "lfo" #N "_s2", "LFO" #N " Step 2", Float, -1, 1,  0.5f, 0, nullptr, "", "LFO " #N)   \
    X(Lfo##N##_S3, "lfo" #N "_s3", "LFO" #N " Step 3", Float, -1, 1, -0.25f, 0, nullptr, "", "LFO " #N)  \
    X(Lfo##N##_S4, "lfo" #N "_s4", "LFO" #N " Step 4", Float, -1, 1,  0.75f, 0, nullptr, "", "LFO " #N)  \
    X(Lfo##N##_S5, "lfo" #N "_s5", "LFO" #N " Step 5", Float, -1, 1, -1.0f, 0, nullptr, "", "LFO " #N)   \
    X(Lfo##N##_S6, "lfo" #N "_s6", "LFO" #N " Step 6", Float, -1, 1,  0.25f, 0, nullptr, "", "LFO " #N)  \
    X(Lfo##N##_S7, "lfo" #N "_s7", "LFO" #N " Step 7", Float, -1, 1, -0.5f, 0, nullptr, "", "LFO " #N)   \
    X(Lfo##N##_S8, "lfo" #N "_s8", "LFO" #N " Step 8", Float, -1, 1,  0.0f, 0, nullptr, "", "LFO " #N)

#define VOX_MODENV(N, A, D, S, R)                                                                                             \
    X(Env##N##_A, "env" #N "_a", "Env" #N " Attack",  Float, 0.0005f, 10, A, 0.5f, nullptr, "s", "Mod Env " #N)           \
    X(Env##N##_D, "env" #N "_d", "Env" #N " Decay",   Float, 0.001f, 10, D, 0.8f, nullptr, "s", "Mod Env " #N)            \
    X(Env##N##_S, "env" #N "_s", "Env" #N " Sustain", Float, 0, 1, S, 0, nullptr, "", "Mod Env " #N)                       \
    X(Env##N##_R, "env" #N "_r", "Env" #N " Release", Float, 0.001f, 15, R, 1.0f, nullptr, "s", "Mod Env " #N)

#define VOX_MODSLOT(N)                                                                                                        \
    X(Mod##N##_Src,   "mod" #N "_src",   "Mod" #N " Source",      Choice, 0, 20, 0, 0, choices::modSources, "", "Matrix")   \
    X(Mod##N##_Dst,   "mod" #N "_dst",   "Mod" #N " Destination", Choice, 0, 31, 0, 0, choices::modDests, "", "Matrix")     \
    X(Mod##N##_Amt,   "mod" #N "_amt",   "Mod" #N " Amount",      Float, -1, 1, 0, 0, nullptr, "", "Matrix")               \
    X(Mod##N##_Pol,   "mod" #N "_pol",   "Mod" #N " Polarity",    Choice, 0, 1, 0, 0, choices::polarity, "", "Matrix")      \
    X(Mod##N##_Curve, "mod" #N "_curve", "Mod" #N " Curve",       Choice, 0, 4, 0, 0, choices::curves, "", "Matrix")        \
    X(Mod##N##_On,    "mod" #N "_on",    "Mod" #N " Enable",      Bool, 0, 1, 1, 0, nullptr, "", "Matrix")

#define VOX_SEQSTEP(N, V)                                                                                                     \
    X(Seq_V##N, "seq_v" #N, "Seq Step " #N " Value",  Float, -1, 1, V, 0, nullptr, "", "Sequencer")                         \
    X(Seq_P##N, "seq_p" #N, "Seq Step " #N " Prob",   Float, 0, 1, 1, 0, nullptr, "", "Sequencer")                          \
    X(Seq_R##N, "seq_r" #N, "Seq Step " #N " Ratchet", Int, 1, 4, 1, 0, nullptr, "x", "Sequencer")

#define VOX_FXSLOT(N, D) X(FxSlot##N, "fx_slot" #N, "FX Slot " #N, Choice, 0, 15, D, 0, choices::fxNames, "", "FX Routing")

#define VOX_PARAM_LIST                                                                                                         \
    /* ---------------- master / performance ---------------- */                                                              \
    X(MasterVol,   "master_vol",   "Master Volume",   Float, -60, 6, -3, -12, nullptr, "dB", "Master")                         \
    X(PlayMode,    "play_mode",    "Play Mode",       Choice, 0, 3, 0, 0, choices::playModes, "", "Master")                      \
    X(Polyphony,   "polyphony",    "Polyphony",       Int, 1, 32, 16, 0, nullptr, "", "Master")                                  \
    X(Glide,       "glide",        "Glide",           Float, 0, 3, 0, 0.3f, nullptr, "s", "Master")                              \
    X(GlideMode,   "glide_mode",   "Glide Mode",      Choice, 0, 1, 0, 0, choices::glideModes, "", "Master")                     \
    X(BendRange,   "bend_range",   "Bend Range",      Int, 0, 24, 2, 0, nullptr, "st", "Master")                                \
    X(MpeOn,       "mpe_on",       "MPE",             Bool, 0, 1, 0, 0, nullptr, "", "Master")                                   \
    X(MpeRange,    "mpe_range",    "MPE Bend Range",  Int, 1, 96, 48, 0, nullptr, "st", "Master")                               \
    X(StackVoices, "stack_voices", "Unison Stack",    Int, 1, 8, 4, 0, nullptr, "", "Master")                                    \
    X(StackDetune, "stack_detune", "Unison Detune",   Float, 0, 1, 0.25f, 0, nullptr, "", "Master")                              \
    X(Spread,      "spread",       "Stereo Spread",   Float, 0, 1, 0.3f, 0, nullptr, "", "Master")                               \
    X(AmpLink,     "amp_link",     "Global Amp Env",  Bool, 0, 1, 1, 0, nullptr, "", "Master")                                   \
    X(AmpA,        "amp_a",        "Amp Attack",      Float, 0.0005f, 10, 0.01f, 0.5f, nullptr, "s", "Master")                   \
    X(AmpD,        "amp_d",        "Amp Decay",       Float, 0.001f, 10, 0.5f, 0.8f, nullptr, "s", "Master")                     \
    X(AmpS,        "amp_s",        "Amp Sustain",     Float, 0, 1, 0.85f, 0, nullptr, "", "Master")                              \
    X(AmpR,        "amp_r",        "Amp Release",     Float, 0.001f, 15, 0.6f, 1.0f, nullptr, "s", "Master")                     \
    X(Macro1,      "macro1",       "Macro Ooze",      Float, 0, 1, 0, 0, nullptr, "", "Master")                                  \
    X(Macro2,      "macro2",       "Macro Motion",    Float, 0, 1, 0, 0, nullptr, "", "Master")                                  \
    /* ---------------- engines common ---------------- */                                                                   \
    VOX_ENGINE_COMMON(1, 1)                                                                                                    \
    VOX_ENGINE_COMMON(2, 1)                                                                                                    \
    VOX_ENGINE_COMMON(3, 0)                                                                                                    \
    /* ---------------- engine 1: analog ---------------- */                                                                 \
    X(Osc1Wave,   "osc1_wave",   "Osc1 Wave",        Choice, 0, 5, 2, 0, choices::osc1Waves, "", "Analog")                     \
    X(Osc1Shape,  "osc1_shape",  "Osc1 Shape",       Float, 0, 1, 0.5f, 0, nullptr, "", "Analog")                              \
    X(Osc1PW,     "osc1_pw",     "Osc1 Pulse Width", Float, 0.05f, 0.95f, 0.5f, 0, nullptr, "", "Analog")                      \
    X(Osc1Sync,   "osc1_sync",   "Osc1 Hard Sync",   Bool, 0, 1, 0, 0, nullptr, "", "Analog")                                  \
    X(Osc1Level,  "osc1_level",  "Osc1 Level",       Float, 0, 1, 0.8f, 0, nullptr, "", "Analog")                              \
    X(Osc2Wave,   "osc2_wave",   "Osc2 Wave",        Choice, 0, 3, 2, 0, choices::oscWaves, "", "Analog")                      \
    X(Osc2Semi,   "osc2_semi",   "Osc2 Semitone",    Int, -24, 24, 0, 0, nullptr, "st", "Analog")                              \
    X(Osc2Fine,   "osc2_fine",   "Osc2 Detune",      Float, -100, 100, 7, 0, nullptr, "ct", "Analog")                          \
    X(Osc2FM,     "osc2_fm",     "Osc2 FM (from Osc3)", Float, 0, 1, 0, 0, nullptr, "", "Analog")                              \
    X(Osc2Level,  "osc2_level",  "Osc2 Level",       Float, 0, 1, 0.6f, 0, nullptr, "", "Analog")                              \
    X(Osc3Wave,   "osc3_wave",   "Osc3 Wave",        Choice, 0, 3, 3, 0, choices::oscWaves, "", "Analog")                      \
    X(Osc3Oct,    "osc3_oct",    "Osc3 Octave",      Int, -3, 2, -1, 0, nullptr, "oct", "Analog")                              \
    X(Osc3Detune, "osc3_detune", "Osc3 Detune",      Float, -100, 100, -4, 0, nullptr, "ct", "Analog")                         \
    X(Osc3Level,  "osc3_level",  "Osc3 Level",       Float, 0, 1, 0, 0, nullptr, "", "Analog")                                 \
    X(SubLevel,   "sub_level",   "Sub Level",        Float, 0, 1, 0, 0, nullptr, "", "Analog")                                 \
    X(SubOct,     "sub_oct",     "Sub Octave",       Choice, 0, 1, 0, 0, choices::subOct, "", "Analog")                        \
    X(NoiseLevel, "noise_level", "Noise Level",      Float, 0, 1, 0, 0, nullptr, "", "Analog")                                 \
    X(NoiseType,  "noise_type",  "Noise Type",       Choice, 0, 1, 0, 0, choices::noiseTypes, "", "Analog")                    \
    X(UniVoices,  "uni_voices",  "Unison Voices",    Int, 1, 8, 1, 0, nullptr, "", "Analog")                                   \
    X(UniDetune,  "uni_detune",  "Unison Detune",    Float, 0, 1, 0.2f, 0, nullptr, "", "Analog")                              \
    X(UniSpread,  "uni_spread",  "Unison Spread",    Float, 0, 1, 0.7f, 0, nullptr, "", "Analog")                              \
    X(Drift,      "drift",       "Analog Drift",     Float, 0, 1, 0.2f, 0, nullptr, "", "Analog")                              \
    X(RingMod,    "ring_mod",    "Ring Mod 1x2",     Float, 0, 1, 0, 0, nullptr, "", "Analog")                                 \
    X(PhaseMod,   "phase_mod",   "Phase Mod 2>1",    Float, 0, 1, 0, 0, nullptr, "", "Analog")                                 \
    X(CrossMod,   "cross_mod",   "Cross Mod 1<>3",   Float, 0, 1, 0, 0, nullptr, "", "Analog")                                 \
    /* ---------------- engine 2: vocal sampler ---------------- */                                                         \
    X(SmpSet,     "smp_set",     "Sample Set A",     Choice, 0, 21, 0, 0, choices::sampleSets, "", "Sampler")                  \
    X(SmpSetB,    "smp_set_b",   "Sample Set B",     Choice, 0, 21, 5, 0, choices::sampleSets, "", "Sampler")                  \
    X(SmpBlend,   "smp_blend",   "A/B Morph",        Float, 0, 1, 0, 0, nullptr, "", "Sampler")                                \
    X(SmpMode,    "smp_mode",    "Playback Mode",    Choice, 0, 2, 0, 0, choices::sampleModes, "", "Sampler")                  \
    X(SmpStart,   "smp_start",   "Sample Start",     Float, 0, 0.99f, 0, 0, nullptr, "", "Sampler")                            \
    X(SmpEnd,     "smp_end",     "Sample End",       Float, 0.01f, 1, 1, 0, nullptr, "", "Sampler")                            \
    X(SmpLoop,    "smp_loop",    "Loop",             Bool, 0, 1, 1, 0, nullptr, "", "Sampler")                                 \
    X(SmpLoopS,   "smp_loop_s",  "Loop Start",       Float, 0, 0.99f, 0.3f, 0, nullptr, "", "Sampler")                         \
    X(SmpLoopE,   "smp_loop_e",  "Loop End",         Float, 0.01f, 1, 0.9f, 0, nullptr, "", "Sampler")                         \
    X(SmpXfade,   "smp_xfade",   "Loop Crossfade",   Float, 0, 0.5f, 0.15f, 0, nullptr, "", "Sampler")                         \
    X(SmpReverse, "smp_reverse", "Reverse",          Bool, 0, 1, 0, 0, nullptr, "", "Sampler")                                 \
    X(SmpPitch,   "smp_pitch",   "Sample Pitch",     Float, -24, 24, 0, 0, nullptr, "st", "Sampler")                           \
    X(SmpFormant, "smp_formant", "Sample Formant",   Float, -12, 12, 0, 0, nullptr, "st", "Sampler")                           \
    X(SmpRR,      "smp_rr",      "Round Robin",      Bool, 0, 1, 1, 0, nullptr, "", "Sampler")                                 \
    X(GrainPos,   "grain_pos",   "Grain Position",   Float, 0, 1, 0.35f, 0, nullptr, "", "Sampler")                            \
    X(GrainSpeed, "grain_speed", "Scan Speed",       Float, -2, 2, 0.25f, 0, nullptr, "x", "Sampler")                          \
    X(GrainSize,  "grain_size",  "Grain Size",       Float, 10, 500, 90, 90, nullptr, "ms", "Sampler")                         \
    X(GrainDens,  "grain_dens",  "Grain Density",    Float, 1, 8, 3, 0, nullptr, "x", "Sampler")                               \
    X(GrainTex,   "grain_tex",   "Grain Texture",    Float, 0, 1, 0.5f, 0, nullptr, "", "Sampler")                             \
    X(GrainRand,  "grain_rand",  "Grain Random",     Float, 0, 1, 0.15f, 0, nullptr, "", "Sampler")                            \
    /* ---------------- engine 3: formant ---------------- */                                                                \
    X(FmX,        "fm_x",        "Vowel Morph X",    Float, 0, 1, 0, 0, nullptr, "", "Formant")                                \
    X(FmY,        "fm_y",        "Vowel Morph Y",    Float, 0, 1, 0.4f, 0, nullptr, "", "Formant")                             \
    X(FmShift,    "fm_shift",    "Formant Freq",     Float, -12, 12, 0, 0, nullptr, "st", "Formant")                           \
    X(FmBw,       "fm_bw",       "Formant Bandwidth", Float, 0.25f, 4, 1, 1, nullptr, "x", "Formant")                          \
    X(FmIntensity,"fm_intensity","Formant Intensity", Float, 0, 1, 0.85f, 0, nullptr, "", "Formant")                           \
    X(FmMove,     "fm_move",     "Formant Movement", Float, 0, 1, 0.1f, 0, nullptr, "", "Formant")                             \
    X(FmMoveRate, "fm_move_rate","Movement Rate",    Float, 0.02f, 8, 0.3f, 0.5f, nullptr, "Hz", "Formant")                    \
    X(FmChar,     "fm_char",     "Vocal Character",  Float, 0, 1, 0.5f, 0, nullptr, "", "Formant")                             \
    X(FmBreath,   "fm_breath",   "Breath",           Float, 0, 1, 0.15f, 0, nullptr, "", "Formant")                            \
    X(FmReso,     "fm_reso",     "Formant Resonance", Float, 0, 1, 0.5f, 0, nullptr, "", "Formant")                            \
    X(FmBright,   "fm_bright",   "Brightness",       Float, -1, 1, 0, 0, nullptr, "", "Formant")                               \
    X(FmSource,   "fm_source",   "Excitation",       Choice, 0, 2, 0, 0, choices::formantSources, "", "Formant")               \
    X(FmNoise,    "fm_noise",    "Noise Excitation", Float, 0, 1, 0.05f, 0, nullptr, "", "Formant")                            \
    X(FmVib,      "fm_vib",      "Vibrato Depth",    Float, 0, 1, 0.15f, 0, nullptr, "", "Formant")                            \
    X(FmVibRate,  "fm_vib_rate", "Vibrato Rate",     Float, 0.5f, 9, 5.2f, 0, nullptr, "Hz", "Formant")                        \
    X(FmEnsemble, "fm_ensemble", "Ensemble",         Float, 0, 1, 0, 0, nullptr, "", "Formant")                                \
    /* ---------------- master filter ---------------- */                                                                   \
    X(MfOn,       "mf_on",       "Master Filter On", Bool, 0, 1, 0, 0, nullptr, "", "Master Filter")                          \
    X(MfType,     "mf_type",     "Master Filter Type", Choice, 0, 5, 0, 0, choices::masterFilterTypes, "", "Master Filter")    \
    X(MfCutoff,   "mf_cutoff",   "Master Cutoff",    Float, 20, 20000, 18000, 1000, nullptr, "Hz", "Master Filter")           \
    X(MfReso,     "mf_reso",     "Master Resonance", Float, 0, 1, 0.1f, 0, nullptr, "", "Master Filter")                      \
    X(MfDrive,    "mf_drive",    "Master Drive",     Float, 0, 1, 0, 0, nullptr, "", "Master Filter")                         \
    /* ---------------- mod envelopes ---------------- */                                                                   \
    VOX_MODENV(1, 0.005f, 0.6f, 0.3f, 0.6f)                                                                                    \
    VOX_MODENV(2, 0.5f, 1.0f, 0.5f, 1.0f)                                                                                      \
    VOX_MODENV(3, 2.0f, 2.0f, 0.0f, 2.0f)                                                                                      \
    /* ---------------- LFOs ---------------- */                                                                            \
    VOX_LFO(1) VOX_LFO(2) VOX_LFO(3) VOX_LFO(4)                                                                                \
    /* ---------------- modulation matrix ---------------- */                                                              \
    VOX_MODSLOT(1)  VOX_MODSLOT(2)  VOX_MODSLOT(3)  VOX_MODSLOT(4)                                                             \
    VOX_MODSLOT(5)  VOX_MODSLOT(6)  VOX_MODSLOT(7)  VOX_MODSLOT(8)                                                             \
    VOX_MODSLOT(9)  VOX_MODSLOT(10) VOX_MODSLOT(11) VOX_MODSLOT(12)                                                            \
    VOX_MODSLOT(13) VOX_MODSLOT(14) VOX_MODSLOT(15) VOX_MODSLOT(16)                                                            \
    /* ---------------- step sequencer ---------------- */                                                                  \
    X(SeqOn,      "seq_on",      "Seq Run",          Bool, 0, 1, 1, 0, nullptr, "", "Sequencer")                               \
    X(SeqDiv,     "seq_div",     "Seq Rate",         Choice, 0, 17, 13, 0, choices::divisions, "", "Sequencer")               \
    X(SeqLen,     "seq_len",     "Seq Length",       Int, 1, 16, 16, 0, nullptr, "", "Sequencer")                              \
    X(SeqSwing,   "seq_swing",   "Seq Swing",        Float, 0, 0.75f, 0, 0, nullptr, "", "Sequencer")                          \
    X(SeqSmooth,  "seq_smooth",  "Seq Smooth",       Float, 0, 1, 0.1f, 0, nullptr, "", "Sequencer")                           \
    VOX_SEQSTEP(1, 1.0f)  VOX_SEQSTEP(2, -0.2f) VOX_SEQSTEP(3, 0.5f)  VOX_SEQSTEP(4, -0.6f)                                 \
    VOX_SEQSTEP(5, 0.8f)  VOX_SEQSTEP(6, 0.1f)  VOX_SEQSTEP(7, -0.9f) VOX_SEQSTEP(8, 0.3f)                                  \
    VOX_SEQSTEP(9, 0.9f)  VOX_SEQSTEP(10, -0.4f) VOX_SEQSTEP(11, 0.6f) VOX_SEQSTEP(12, -0.1f)                               \
    VOX_SEQSTEP(13, 0.7f) VOX_SEQSTEP(14, -0.7f) VOX_SEQSTEP(15, 0.2f) VOX_SEQSTEP(16, -1.0f)                               \
    /* ---------------- arpeggiator ---------------- */                                                                     \
    X(ArpOn,      "arp_on",      "Arp On",           Bool, 0, 1, 0, 0, nullptr, "", "Arpeggiator")                             \
    X(ArpMode,    "arp_mode",    "Arp Mode",         Choice, 0, 6, 0, 0, choices::arpModes, "", "Arpeggiator")                \
    X(ArpSync,    "arp_sync",    "Arp Tempo Sync",   Bool, 0, 1, 1, 0, nullptr, "", "Arpeggiator")                             \
    X(ArpDiv,     "arp_div",     "Arp Rate",         Choice, 0, 17, 13, 0, choices::divisions, "", "Arpeggiator")            \
    X(ArpRateHz,  "arp_rate_hz", "Arp Free Rate",    Float, 0.5f, 30, 8, 6, nullptr, "Hz", "Arpeggiator")                      \
    X(ArpGate,    "arp_gate",    "Arp Gate",         Float, 0.05f, 1.5f, 0.6f, 0, nullptr, "", "Arpeggiator")                  \
    X(ArpOct,     "arp_oct",     "Arp Octaves",      Int, 1, 4, 1, 0, nullptr, "", "Arpeggiator")                              \
    X(ArpSwing,   "arp_swing",   "Arp Swing",        Float, 0, 0.75f, 0, 0, nullptr, "", "Arpeggiator")                        \
    X(ArpVelMode, "arp_vel_mode","Arp Velocity",     Choice, 0, 2, 0, 0, choices::arpVelModes, "", "Arpeggiator")             \
    X(ArpVel,     "arp_vel",     "Arp Fixed Velocity", Int, 1, 127, 100, 0, nullptr, "", "Arpeggiator")                     \
    X(ArpHold,    "arp_hold",    "Arp Hold",         Bool, 0, 1, 0, 0, nullptr, "", "Arpeggiator")                             \
    X(ArpRetrig,  "arp_retrig",  "Arp Retrigger",    Bool, 0, 1, 1, 0, nullptr, "", "Arpeggiator")                             \
    /* ---------------- effects: routing ---------------- */                                                                \
    X(FxRoute,    "fx_route",    "FX Routing",       Choice, 0, 1, 0, 0, choices::fxRouting, "", "FX Routing")                 \
    VOX_FXSLOT(1, 13) VOX_FXSLOT(2, 6) VOX_FXSLOT(3, 7) VOX_FXSLOT(4, 8) \
    VOX_FXSLOT(5, 9) VOX_FXSLOT(6, 10) VOX_FXSLOT(7, 11) VOX_FXSLOT(8, 3) \
    VOX_FXSLOT(9, 4) VOX_FXSLOT(10, 5) VOX_FXSLOT(11, 15) VOX_FXSLOT(12, 2) \
    VOX_FXSLOT(13, 1) VOX_FXSLOT(14, 0) VOX_FXSLOT(15, 12) VOX_FXSLOT(16, 14) \
    /* ---------------- FX 1 reverb ---------------- */                                                                    \
    X(RvbOn,    "rvb_on",    "Reverb On",        Bool, 0, 1, 1, 0, nullptr, "", "Reverb")                                      \
    X(RvbMix,   "rvb_mix",   "Reverb Mix",       Float, 0, 1, 0.25f, 0, nullptr, "", "Reverb")                                  \
    X(RvbType,  "rvb_type",  "Reverb Type",      Choice, 0, 3, 1, 0, choices::reverbTypes, "", "Reverb")                        \
    X(RvbSize,  "rvb_size",  "Reverb Size",      Float, 0, 1, 0.6f, 0, nullptr, "", "Reverb")                                   \
    X(RvbDecay, "rvb_decay", "Reverb Decay",     Float, 0.2f, 30, 3.5f, 3, nullptr, "s", "Reverb")                              \
    X(RvbDamp,  "rvb_damp",  "Reverb Damping",   Float, 0, 1, 0.45f, 0, nullptr, "", "Reverb")                                  \
    X(RvbPre,   "rvb_pre",   "Reverb Predelay",  Float, 0, 250, 15, 0, nullptr, "ms", "Reverb")                                 \
    X(RvbWidth, "rvb_width", "Reverb Width",     Float, 0, 1, 1, 0, nullptr, "", "Reverb")                                      \
    /* ---------------- FX 2 stereo delay ---------------- */                                                              \
    X(DlyOn,    "dly_on",    "Delay On",         Bool, 0, 1, 1, 0, nullptr, "", "Stereo Delay")                                \
    X(DlyMix,   "dly_mix",   "Delay Mix",        Float, 0, 1, 0.18f, 0, nullptr, "", "Stereo Delay")                            \
    X(DlySync,  "dly_sync",  "Delay Sync",       Bool, 0, 1, 1, 0, nullptr, "", "Stereo Delay")                                \
    X(DlyDiv,   "dly_div",   "Delay Division",   Choice, 0, 17, 9, 0, choices::divisions, "", "Stereo Delay")                  \
    X(DlyTime,  "dly_time",  "Delay Time",       Float, 1, 2000, 350, 400, nullptr, "ms", "Stereo Delay")                       \
    X(DlyFb,    "dly_fb",    "Delay Feedback",   Float, 0, 0.98f, 0.4f, 0, nullptr, "", "Stereo Delay")                         \
    X(DlyPP,    "dly_pp",    "Ping Pong",        Bool, 0, 1, 1, 0, nullptr, "", "Stereo Delay")                                \
    X(DlyTone,  "dly_tone",  "Delay Tone",       Float, 0, 1, 0.6f, 0, nullptr, "", "Stereo Delay")                             \
    X(DlySpread,"dly_spread","Delay Offset R",   Float, -0.5f, 0.5f, 0, 0, nullptr, "", "Stereo Delay")                         \
    /* ---------------- FX 3 tape delay ---------------- */                                                                \
    X(TdlOn,    "tdl_on",    "Tape Delay On",    Bool, 0, 1, 0, 0, nullptr, "", "Tape Delay")                                  \
    X(TdlMix,   "tdl_mix",   "Tape Mix",         Float, 0, 1, 0.25f, 0, nullptr, "", "Tape Delay")                              \
    X(TdlTime,  "tdl_time",  "Tape Time",        Float, 20, 1500, 420, 400, nullptr, "ms", "Tape Delay")                        \
    X(TdlFb,    "tdl_fb",    "Tape Feedback",    Float, 0, 1.05f, 0.45f, 0, nullptr, "", "Tape Delay")                          \
    X(TdlWow,   "tdl_wow",   "Tape Wow",         Float, 0, 1, 0.3f, 0, nullptr, "", "Tape Delay")                               \
    X(TdlFlutter,"tdl_flutter","Tape Flutter",   Float, 0, 1, 0.2f, 0, nullptr, "", "Tape Delay")                               \
    X(TdlSat,   "tdl_sat",   "Tape Saturation",  Float, 0, 1, 0.4f, 0, nullptr, "", "Tape Delay")                               \
    X(TdlTone,  "tdl_tone",  "Tape Tone",        Float, 0, 1, 0.45f, 0, nullptr, "", "Tape Delay")                              \
    /* ---------------- FX 4 chorus ---------------- */                                                                    \
    X(ChoOn,    "cho_on",    "Chorus On",        Bool, 0, 1, 0, 0, nullptr, "", "Chorus")                                      \
    X(ChoMix,   "cho_mix",   "Chorus Mix",       Float, 0, 1, 0.4f, 0, nullptr, "", "Chorus")                                   \
    X(ChoRate,  "cho_rate",  "Chorus Rate",      Float, 0.02f, 5, 0.6f, 0.6f, nullptr, "Hz", "Chorus")                          \
    X(ChoDepth, "cho_depth", "Chorus Depth",     Float, 0, 1, 0.45f, 0, nullptr, "", "Chorus")                                  \
    X(ChoVoices,"cho_voices","Chorus Voices",    Int, 1, 4, 3, 0, nullptr, "", "Chorus")                                        \
    X(ChoWidth, "cho_width", "Chorus Width",     Float, 0, 1, 0.8f, 0, nullptr, "", "Chorus")                                   \
    /* ---------------- FX 5 flanger ---------------- */                                                                   \
    X(FlaOn,    "fla_on",    "Flanger On",       Bool, 0, 1, 0, 0, nullptr, "", "Flanger")                                     \
    X(FlaMix,   "fla_mix",   "Flanger Mix",      Float, 0, 1, 0.5f, 0, nullptr, "", "Flanger")                                  \
    X(FlaRate,  "fla_rate",  "Flanger Rate",     Float, 0.02f, 5, 0.25f, 0.5f, nullptr, "Hz", "Flanger")                        \
    X(FlaDepth, "fla_depth", "Flanger Depth",    Float, 0, 1, 0.6f, 0, nullptr, "", "Flanger")                                  \
    X(FlaFb,    "fla_fb",    "Flanger Feedback", Float, -0.95f, 0.95f, 0.5f, 0, nullptr, "", "Flanger")                         \
    X(FlaManual,"fla_manual","Flanger Manual",   Float, 0, 1, 0.3f, 0, nullptr, "", "Flanger")                                  \
    /* ---------------- FX 6 phaser ---------------- */                                                                    \
    X(PhaOn,    "pha_on",    "Phaser On",        Bool, 0, 1, 0, 0, nullptr, "", "Phaser")                                      \
    X(PhaMix,   "pha_mix",   "Phaser Mix",       Float, 0, 1, 0.5f, 0, nullptr, "", "Phaser")                                   \
    X(PhaRate,  "pha_rate",  "Phaser Rate",      Float, 0.02f, 5, 0.3f, 0.5f, nullptr, "Hz", "Phaser")                          \
    X(PhaDepth, "pha_depth", "Phaser Depth",     Float, 0, 1, 0.7f, 0, nullptr, "", "Phaser")                                   \
    X(PhaFb,    "pha_fb",    "Phaser Feedback",  Float, -0.9f, 0.9f, 0.4f, 0, nullptr, "", "Phaser")                            \
    X(PhaStages,"pha_stages","Phaser Stages",    Choice, 0, 3, 1, 0, choices::phaserStages, "", "Phaser")                       \
    /* ---------------- FX 7 saturation ---------------- */                                                                \
    X(SatOn,    "sat_on",    "Saturation On",    Bool, 0, 1, 0, 0, nullptr, "", "Saturation")                                  \
    X(SatMix,   "sat_mix",   "Saturation Mix",   Float, 0, 1, 1, 0, nullptr, "", "Saturation")                                  \
    X(SatDrive, "sat_drive", "Saturation Drive", Float, 0, 1, 0.3f, 0, nullptr, "", "Saturation")                               \
    X(SatTone,  "sat_tone",  "Saturation Tone",  Float, 0, 1, 0.5f, 0, nullptr, "", "Saturation")                               \
    X(SatBias,  "sat_bias",  "Saturation Bias",  Float, 0, 1, 0.2f, 0, nullptr, "", "Saturation")                               \
    /* ---------------- FX 8 distortion ---------------- */                                                               \
    X(DstOn,    "dst_on",    "Distortion On",    Bool, 0, 1, 0, 0, nullptr, "", "Distortion")                                  \
    X(DstMix,   "dst_mix",   "Distortion Mix",   Float, 0, 1, 1, 0, nullptr, "", "Distortion")                                  \
    X(DstDrive, "dst_drive", "Distortion Drive", Float, 0, 1, 0.4f, 0, nullptr, "", "Distortion")                               \
    X(DstType,  "dst_type",  "Distortion Type",  Choice, 0, 4, 0, 0, choices::distTypes, "", "Distortion")                      \
    X(DstTone,  "dst_tone",  "Distortion Tone",  Float, 0, 1, 0.5f, 0, nullptr, "", "Distortion")                               \
    X(DstOut,   "dst_out",   "Distortion Output", Float, -24, 6, -6, 0, nullptr, "dB", "Distortion")                            \
    /* ---------------- FX 9 bit crusher ---------------- */                                                              \
    X(CrsOn,    "crs_on",    "Crusher On",       Bool, 0, 1, 0, 0, nullptr, "", "Bit Crusher")                                 \
    X(CrsMix,   "crs_mix",   "Crusher Mix",      Float, 0, 1, 0.6f, 0, nullptr, "", "Bit Crusher")                              \
    X(CrsBits,  "crs_bits",  "Bit Depth",        Float, 2, 16, 8, 0, nullptr, "bit", "Bit Crusher")                             \
    X(CrsRate,  "crs_rate",  "Downsample",       Float, 1, 40, 4, 6, nullptr, "x", "Bit Crusher")                               \
    X(CrsJitter,"crs_jitter","Crusher Jitter",   Float, 0, 1, 0, 0, nullptr, "", "Bit Crusher")                                 \
    /* ---------------- FX 10 stutter ---------------- */                                                                 \
    X(StuOn,    "stu_on",    "Stutter On",       Bool, 0, 1, 0, 0, nullptr, "", "Stutter")                                     \
    X(StuMix,   "stu_mix",   "Stutter Mix",      Float, 0, 1, 1, 0, nullptr, "", "Stutter")                                     \
    X(StuDiv,   "stu_div",   "Stutter Rate",     Choice, 0, 17, 13, 0, choices::divisions, "", "Stutter")                      \
    X(StuRepeats,"stu_repeats","Repeat Count",   Int, 1, 16, 4, 0, nullptr, "", "Stutter")                                      \
    X(StuGate,  "stu_gate",  "Stutter Gate",     Float, 0.05f, 1, 0.8f, 0, nullptr, "", "Stutter")                              \
    X(StuRetrig,"stu_retrig","Retrigger Bars",   Choice, 0, 17, 3, 0, choices::divisions, "", "Stutter")                       \
    X(StuRandom,"stu_random","Stutter Random",   Float, 0, 1, 0, 0, nullptr, "", "Stutter")                                     \
    X(StuSize,  "stu_size",  "Buffer Size",      Float, 0.05f, 1, 1, 0, nullptr, "", "Stutter")                                 \
    X(StuReverse,"stu_reverse","Stutter Reverse", Bool, 0, 1, 0, 0, nullptr, "", "Stutter")                                     \
    X(StuPitch, "stu_pitch", "Pitch Step",       Float, -12, 12, 0, 0, nullptr, "st", "Stutter")                                \
    X(StuGrain, "stu_grain", "Grain Smooth",     Float, 0, 1, 0.2f, 0, nullptr, "", "Stutter")                                  \
    X(StuPattern,"stu_pattern","Rhythm Pattern", Choice, 0, 7, 0, 0, choices::stutterPatterns, "", "Stutter")                   \
    /* ---------------- FX 11 glitch ---------------- */                                                                  \
    X(GliOn,    "gli_on",    "Glitch On",        Bool, 0, 1, 0, 0, nullptr, "", "Glitch")                                      \
    X(GliMix,   "gli_mix",   "Glitch Mix",       Float, 0, 1, 1, 0, nullptr, "", "Glitch")                                      \
    X(GliDiv,   "gli_div",   "Glitch Slice",     Choice, 0, 17, 13, 0, choices::divisions, "", "Glitch")                       \
    X(GliChance,"gli_chance","Glitch Chance",    Float, 0, 1, 0.35f, 0, nullptr, "", "Glitch")                                  \
    X(GliReverse,"gli_reverse","Reverse Chance", Float, 0, 1, 0.3f, 0, nullptr, "", "Glitch")                                   \
    X(GliPitch, "gli_pitch", "Pitch Jumps",      Float, 0, 1, 0.3f, 0, nullptr, "", "Glitch")                                   \
    X(GliStop,  "gli_stop",  "Tape Stop Chance", Float, 0, 1, 0.15f, 0, nullptr, "", "Glitch")                                  \
    /* ---------------- FX 12 drift ---------------- */                                                                   \
    X(DrfOn,    "drf_on",    "Drift On",         Bool, 0, 1, 0, 0, nullptr, "", "Drift")                                       \
    X(DrfMix,   "drf_mix",   "Drift Mix",        Float, 0, 1, 1, 0, nullptr, "", "Drift")                                       \
    X(DrfDepth, "drf_depth", "Drift Depth",      Float, 0, 1, 0.3f, 0, nullptr, "", "Drift")                                    \
    X(DrfRate,  "drf_rate",  "Drift Rate",       Float, 0.05f, 4, 0.4f, 0.5f, nullptr, "Hz", "Drift")                           \
    X(DrfNoise, "drf_noise", "Drift Hiss",       Float, 0, 1, 0, 0, nullptr, "", "Drift")                                       \
    /* ---------------- FX 13 widener ---------------- */                                                                 \
    X(WidOn,    "wid_on",    "Widener On",       Bool, 0, 1, 1, 0, nullptr, "", "Widener")                                     \
    X(WidWidth, "wid_width", "Width",            Float, 0, 2, 1.15f, 0, nullptr, "", "Widener")                                 \
    X(WidHaas,  "wid_haas",  "Haas Delay",       Float, 0, 25, 0, 0, nullptr, "ms", "Widener")                                  \
    X(WidMonoLo,"wid_monolo","Bass Mono",        Float, 20, 500, 120, 0, nullptr, "Hz", "Widener")                              \
    /* ---------------- FX 14 EQ ---------------- */                                                                      \
    X(EqOn,     "eq_on",     "EQ On",            Bool, 0, 1, 0, 0, nullptr, "", "EQ")                                          \
    X(EqLowG,   "eq_low_g",  "Low Shelf Gain",   Float, -18, 18, 0, 0, nullptr, "dB", "EQ")                                    \
    X(EqLowF,   "eq_low_f",  "Low Shelf Freq",   Float, 30, 600, 150, 150, nullptr, "Hz", "EQ")                                \
    X(EqMidG,   "eq_mid_g",  "Mid Gain",         Float, -18, 18, 0, 0, nullptr, "dB", "EQ")                                    \
    X(EqMidF,   "eq_mid_f",  "Mid Freq",         Float, 150, 8000, 1200, 1200, nullptr, "Hz", "EQ")                            \
    X(EqMidQ,   "eq_mid_q",  "Mid Q",            Float, 0.2f, 8, 0.9f, 1, nullptr, "", "EQ")                                   \
    X(EqHighG,  "eq_high_g", "High Shelf Gain",  Float, -18, 18, 0, 0, nullptr, "dB", "EQ")                                    \
    X(EqHighF,  "eq_high_f", "High Shelf Freq",  Float, 1500, 18000, 6000, 6000, nullptr, "Hz", "EQ")                          \
    X(EqLoCut,  "eq_locut",  "Low Cut",          Float, 20, 1000, 20, 100, nullptr, "Hz", "EQ")                                \
    X(EqHiCut,  "eq_hicut",  "High Cut",         Float, 1000, 20000, 20000, 8000, nullptr, "Hz", "EQ")                         \
    /* ---------------- FX 15 compressor ---------------- */                                                              \
    X(CmpOn,    "cmp_on",    "Compressor On",    Bool, 0, 1, 0, 0, nullptr, "", "Compressor")                                  \
    X(CmpMix,   "cmp_mix",   "Compressor Mix",   Float, 0, 1, 1, 0, nullptr, "", "Compressor")                                  \
    X(CmpThresh,"cmp_thresh","Threshold",        Float, -48, 0, -14, 0, nullptr, "dB", "Compressor")                            \
    X(CmpRatio, "cmp_ratio", "Ratio",            Float, 1, 20, 3, 4, nullptr, ":1", "Compressor")                               \
    X(CmpAttack,"cmp_attack","Comp Attack",      Float, 0.1f, 100, 8, 10, nullptr, "ms", "Compressor")                          \
    X(CmpRelease,"cmp_release","Comp Release",   Float, 10, 1500, 150, 150, nullptr, "ms", "Compressor")                        \
    X(CmpMakeup,"cmp_makeup","Makeup Gain",      Float, 0, 24, 3, 0, nullptr, "dB", "Compressor")                               \
    X(CmpKnee,  "cmp_knee",  "Knee",             Float, 0, 18, 6, 0, nullptr, "dB", "Compressor")                               \
    /* ---------------- FX 16 granular ---------------- */                                                                \
    X(GrnOn,    "grn_on",    "Granular On",      Bool, 0, 1, 0, 0, nullptr, "", "Granular FX")                                 \
    X(GrnMix,   "grn_mix",   "Granular Mix",     Float, 0, 1, 0.4f, 0, nullptr, "", "Granular FX")                              \
    X(GrnSize,  "grn_size",  "Granular Size",    Float, 10, 400, 80, 80, nullptr, "ms", "Granular FX")                          \
    X(GrnDens,  "grn_dens",  "Granular Density", Float, 1, 40, 12, 10, nullptr, "/s", "Granular FX")                            \
    X(GrnPitch, "grn_pitch", "Granular Pitch",   Float, -24, 24, 0, 0, nullptr, "st", "Granular FX")                            \
    X(GrnSpray, "grn_spray", "Granular Spray",   Float, 0, 1, 0.4f, 0, nullptr, "", "Granular FX")                              \
    X(GrnFb,    "grn_fb",    "Granular Feedback", Float, 0, 0.9f, 0.2f, 0, nullptr, "", "Granular FX")                          \
    X(GrnFreeze,"grn_freeze","Granular Freeze",  Bool, 0, 1, 0, 0, nullptr, "", "Granular FX")

// ---------------------------------------------------------------- enum
enum P : int
{
#define X(e, id, name, kind, mn, mx, df, ctr, ch, unit, grp) e,
    VOX_PARAM_LIST
#undef X
    NumParams
};

const ParamDef& paramDef (int index) noexcept;
int findParam (const char* id) noexcept; // -1 if unknown
int numChoices (const ParamDef& d) noexcept;

// handy group offsets
inline int engineParam (int engine /*0..2*/, int e1Param) noexcept
{
    constexpr int stride = E2_On - E1_On;
    return e1Param + engine * stride;
}
inline int lfoParam (int lfo, int lfo1Param) noexcept { return lfo1Param + lfo * (Lfo2_Wave - Lfo1_Wave); }
inline int envParam (int env, int env1Param) noexcept { return env1Param + env * (Env2_A - Env1_A); }
inline int modParam (int slot, int mod1Param) noexcept { return mod1Param + slot * (Mod2_Src - Mod1_Src); }
inline int seqParam (int step, int seq1Param) noexcept { return seq1Param + step * (Seq_V2 - Seq_V1); }

// ---------------------------------------------------------------- mod sources / destinations
enum ModSource : int
{
    SrcNone = 0, SrcLfo1, SrcLfo2, SrcLfo3, SrcLfo4, SrcEnv1, SrcEnv2, SrcEnv3,
    SrcVelocity, SrcAftertouch, SrcPolyAT, SrcModWheel, SrcPitchBend, SrcExpression,
    SrcRandom, SrcKeyTrack, SrcEnvFollow, SrcStepSeq, SrcMpeTimbre, SrcMacro1, SrcMacro2,
    NumModSources
};

enum ModDest : int
{
    DstNone = 0, DstPitch, DstOsc1Pitch, DstOsc2Pitch, DstPulseWidth, DstOscMix, DstCutoff, DstResonance,
    DstFormantFreq, DstFormantX, DstFormantY, DstSamplePos, DstSamplePitch, DstGrainDensity,
    DstPan, DstWidth, DstVolume, DstE1Vol, DstE2Vol, DstE3Vol, DstBreath, DstDriveFilter, DstGrainSize,
    // global destinations (evaluated once per block)
    DstMasterCutoff, DstDistDrive, DstDelayTime, DstDelayFb, DstReverbMix, DstChorusDepth, DstStutterMix,
    DstCrushAmount, DstFxSendAll,
    NumModDests
};
constexpr int kFirstGlobalDest = DstMasterCutoff;

} // namespace vox
