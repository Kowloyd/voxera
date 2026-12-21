// VOXERA – 16-slot effect rack with serial / parallel routing
#pragma once
#include "Effects.h"

namespace vox
{
enum FxId : int { FxReverb = 0, FxDelay, FxTape, FxChorus, FxFlanger, FxPhaser, FxSaturation, FxDistortion,
                  FxCrusher, FxStutter, FxGlitch, FxDrift, FxWidener, FxEq, FxCompressor, FxGranular };

struct GlobalMods
{
    float distDrive = 0, delayTime = 0, delayFb = 0, reverbMix = 0, chorusDepth = 0, stutterMix = 0, crush = 0;
};

class FXChain
{
public:
    void prepare (float sampleRate, int maxBlock);
    void reset();
    /** Read effect settings from the parameter snapshot (once per block). */
    void update (const float* pv, const Transport& tr, const GlobalMods& gm);
    void process (float* L, float* R, int n, const Transport& tr) noexcept;

    float compressorGainReduction() const noexcept { return comp.getGainReductionDb(); }

private:
    void runEffect (int id, float* L, float* R, int n, const Transport& tr) noexcept;

    float sr = 48000.0f;
    int maxBlock = 512;
    bool enabled[kNumFx] {};
    int order[kNumFx] {};
    int orderCount = 0;
    bool parallel = false;

    Reverb reverb;           Reverb::Settings sReverb;
    StereoDelay delay;       StereoDelay::Settings sDelay;
    TapeDelay tape;          TapeDelay::Settings sTape;
    Chorus chorus;           Chorus::Settings sChorus;
    Flanger flanger;         Flanger::Settings sFlanger;
    Phaser phaser;           Phaser::Settings sPhaser;
    Saturation saturation;   Saturation::Settings sSat;
    Distortion distortion;   Distortion::Settings sDist;
    BitCrusher crusher;      BitCrusher::Settings sCrush;
    Stutter stutter;         Stutter::Settings sStutter;
    Glitch glitch;           Glitch::Settings sGlitch;
    DriftFx drift;             DriftFx::Settings sDrift;
    Widener widener;         Widener::Settings sWiden;
    Equalizer eq;            Equalizer::Settings sEq;
    Compressor comp;         Compressor::Settings sComp;
    GranularFx granular;     GranularFx::Settings sGran;

    std::vector<float> inL, inR, tmpL, tmpR, accL, accR;
};
} // namespace vox
