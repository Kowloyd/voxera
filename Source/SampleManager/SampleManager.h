// VOXERA – asynchronous sample management: renders factory sets and loads user WAV/AIFF files
// on a background thread, then publishes them lock-free to the synth's sample slots.
#pragma once
#include <JuceHeader.h>
#include "../Synth/Synth.h"
#include "../Engines/VocalSampleEngine/VocalRenderer.h"
#include <map>
#include <mutex>

namespace vox
{
class SampleManager : private juce::Thread
{
public:
    explicit SampleManager (Synth& s);
    ~SampleManager() override;

    void start() { startThread (juce::Thread::Priority::low); }

    /** Message thread: request the set indices currently selected by the parameters. */
    void requestSets (int setA, int setB);

    /** Message thread: assign a user audio file to user slot 0/1 (choices 20/21). */
    bool setUserFile (int userSlot, const juce::File& file);
    juce::File getUserFile (int userSlot) const;

    /** Folders */
    static juce::File getUserSampleFolder();

    // ---- GUI helpers (thread-safe)
    juce::String getStatus() const;
    juce::String getSetName (int slot) const;
    /** Downsampled peak envelope of the first zone of the given slot (for the waveform view). */
    std::vector<float> getThumbnail (int slot) const;
    float getRootHz (int slot) const;

    juce::StringArray getSupportedExtensions() const { return { "*.wav", "*.aif", "*.aiff", "*.flac" }; }

private:
    void run() override;
    SampleSetPtr obtain (int index);
    SampleSetPtr loadUserFile (const juce::File& f);
    void makeThumbnail (int slot, const SampleSetPtr& s);

    Synth& synth;
    juce::AudioFormatManager formats;

    std::atomic<int> wantA { 0 }, wantB { 5 };
    int publishedA = -1, publishedB = -1;
    juce::uint32 userVersion[2] {}, publishedUserVersion[2][2] {};
    std::atomic<juce::uint32> userVersionAtomic[2];
    juce::WaitableEvent wake;

    mutable std::mutex lock; // guards everything below
    juce::File userFiles[2];
    std::map<int, SampleSetPtr> factoryCache;
    std::vector<int> lru;
    SampleSetPtr userSets[2];
    juce::String status, setNames[2];
    std::vector<float> thumbs[2];
    float rootHz[2] {};
};
} // namespace vox
