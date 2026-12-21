// VOXERA – top-level synthesizer core (JUCE independent). Owns voices, global modulation, arp, sequencer, FX.
#pragma once
#include "Voice.h"
#include "../Arpeggiator/Arpeggiator.h"
#include "../Sequencer/StepSequencer.h"
#include "../Effects/FXChain.h"
#include "../Core/Transport.h"
#include <atomic>
#include <vector>

namespace vox
{
class Synth
{
public:
    static constexpr int kMaxPolyphony = 32;
    static constexpr int kPoolSize = 40;      // extra voices let stolen notes fade out click-free
    static constexpr int kInternalBlock = 128;
    static constexpr int kScopeSize = 2048;

    Synth();
    ~Synth();
    Synth (const Synth&) = delete;
    Synth& operator= (const Synth&) = delete;

    void prepare (double sampleRate, int maxHostBlock);
    void reset();

    // ---- parameters
    /** Optional: point the synth at externally owned atomics (e.g. JUCE APVTS raw values), NumParams entries. */
    void setParameterPointers (const std::atomic<float>* const* ptrs) noexcept { extParams = ptrs; }
    void setParam (int index, float value) noexcept { own[index].store (value, std::memory_order_relaxed); }
    float getParam (int index) const noexcept { return extParams ? extParams[index]->load() : own[index].load(); }
    void loadDefaults() noexcept;

    // ---- sample sets (A = engine-2 set, B = morph set)
    SampleSlot& sampleSlot (int i) noexcept { return slots[i & 1]; }
    uint64_t getBlockCounter() const noexcept { return blockCounter.load(); }

    /** Render n samples. events must be sorted by sampleOffset (0..n-1). Output buffers are overwritten. */
    void process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents, const Transport& tr) noexcept;

    // ---- telemetry for the GUI (written by the audio thread)
    std::atomic<float> peakL { 0 }, peakR { 0 }, envFollowOut { 0 }, seqOut { 0 };
    std::atomic<int> activeVoiceCount { 0 }, seqStep { -1 }, arpStep { 0 }, lastNote { -1 };
    std::atomic<uint32_t> midiEventCounter { 0 };
    float scope[kScopeSize] {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> lfoView[kNumLfos] {};

private:
    void snapshotParams() noexcept;
    void buildSettings (const Transport& tr) noexcept;
    void handleEvent (const MidiEvent& e) noexcept;
    void noteOn (int note, float vel, int ch) noexcept;
    void noteOff (int note, int ch) noexcept;
    void allNotesOff (bool hard) noexcept;
    Voice* allocateVoice() noexcept;
    void startVoice (Voice* v, int note, float vel, int ch, bool legato, float stackDet, float stackPan) noexcept;
    void renderVoices (int start, int len) noexcept;
    void processChunk (float* outL, float* outR, int n, const MidiEvent* ev, int numEv, const Transport& tr) noexcept;
    void updateGlobalModulation (int n, const Transport& tr) noexcept;

    double sampleRate = 48000.0;
    int maxBlock = 512;

    const std::atomic<float>* const* extParams = nullptr;
    std::atomic<float> own[NumParams];
    float pv[NumParams] {};

    BlockSettings bs;
    GlobalSources gs;
    Voice voices[kPoolSize];
    SampleSlot slots[2];
    const SampleSet* curSetA = nullptr;
    const SampleSet* curSetB = nullptr;

    // performance state
    int playMode = 0, polyphony = 16;
    bool sustainDown = false, mpe = false;
    float bendRange = 2, mpeRange = 48;
    float chanBend[17] {}, chanPressure[17] {}, chanTimbre[17] {};
    int monoStack[16] {}; float monoVel[16] {}; int monoCount = 0;
    float lastPlayedPitch = -1.0f;
    uint64_t ageCounter = 0;
    unsigned rrCounter = 0;
    uint32_t seedCounter = 1;

    // global modulators
    Lfo globalLfo[kNumLfos];
    ModOutputs gmods;
    StepSequencer seq;
    SeqSettings seqSettings;
    Arpeggiator arp;
    ArpSettings arpSettings;
    bool arpWasOn = false;
    float envFollow = 0;

    // buses
    std::vector<float> bus[kNumEngines][2];
    std::vector<float> dryL, dryR, fxL, fxR;
    FXChain fx;
    MultiFilter masterFilt[2];
    Smoother masterGain;
    float sendPrev[kNumEngines] { 1, 1, 1 };

    std::vector<MidiEvent> merged, arpEvents, chunkEvents;
    std::atomic<uint64_t> blockCounter { 0 };
};
} // namespace vox
