// VOXERA – Hybrid Vocal Synthesizer: JUCE audio processor (VST3 / AU / Standalone)
#pragma once
#include <JuceHeader.h>
#include "Synth/Synth.h"
#include "MIDI/MidiLearn.h"
#include "SampleManager/SampleManager.h"
#include "Presets/PresetManager.h"

class VoxeraProcessor : public juce::AudioProcessor
{
public:
    VoxeraProcessor();
    ~VoxeraProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VOXERA"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    // programs map onto the factory bank (MIDI Program Change + bank select reach all 500)
    int getNumPrograms() override { return vox::kNumFactoryPresets; }
    int getCurrentProgram() override { return juce::jmax (0, currentProgram); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- public model for the editor
    juce::AudioProcessorValueTreeState apvts;
    std::array<juce::RangedAudioParameter*, vox::NumParams> params {};
    vox::Synth synth;
    vox::MidiLearn midiLearn;
    std::unique_ptr<vox::SampleManager> samples;
    std::unique_ptr<vox::PresetManager> presets;

    // pattern memory for the step sequencer (4 patterns × 16 steps × value/prob/ratchet)
    void storePattern (int slot);
    void recallPattern (int slot);
    bool patternUsed (int slot) const { return patternValid[juce::jlimit (0, 3, slot)]; }

    float getUiScale() const noexcept { return uiScale; }
    void setUiScale (float s) noexcept { uiScale = juce::jlimit (0.5f, 1.5f, s); }
    double getHostBpm() const noexcept { return lastBpm.load(); }
    bool isHostPlaying() const noexcept { return lastPlaying.load(); }

    std::atomic<int> uiPresetChangedCounter { 0 };

private:
    class Housekeeping;
    std::unique_ptr<Housekeeping> housekeeping;

    void convertMidi (const juce::MidiBuffer& midi, int numSamples);
    void resetParametersToDefault();

    std::vector<vox::MidiEvent> events;
    std::unique_ptr<const std::atomic<float>*[]> rawPtrs;
    juce::AudioBuffer<float> monoScratch;
    std::atomic<int> pendingProgram { -1 };
    int bankMsb = 0, bankLsb = 0;
    int currentProgram = -1;
    float uiScale = 1.0f;

    // MIDI clock follower (used when the host provides no tempo, e.g. standalone)
    double clockLastSample = -1.0, clockInterval = 0.0, sampleCounter = 0.0;
    bool clockRunning = false;
    double clockPpq = 0.0;
    double currentSampleRate = 48000.0;
    std::atomic<double> lastBpm { 120.0 };
    std::atomic<bool> lastPlaying { false };

    float pattern[4][vox::kNumSeqSteps][3] {};
    bool patternValid[4] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxeraProcessor)
};
