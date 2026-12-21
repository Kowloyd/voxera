// VOXERA – immutable multisample set shared between the loader threads and the audio thread
#pragma once
#include <vector>
#include <string>
#include <atomic>
#include <memory>
#include <cmath>
#include <cstdlib>

namespace vox
{
struct SampleZone
{
    int rootKey = 60, lowKey = 0, highKey = 127, lowVel = 0, highVel = 127, rrIndex = 0;
    double sampleRate = 48000.0;
    float rootHz = 261.63f;      // fundamental of the recording (for Formant Lock); <=0 if unpitched
    std::vector<float> left, right;
    int length() const noexcept { return (int) left.size(); }
    bool stereo() const noexcept { return ! right.empty(); }
};

/** A set is built entirely off the audio thread and never modified afterwards. */
struct SampleSet
{
    std::string name;
    std::vector<SampleZone> zones;
    mutable std::atomic<int> users { 0 }; // voices currently playing from this set

    /** Choose a zone. rrCounter selects among round-robin alternatives. Never allocates. */
    const SampleZone* find (int note, int velocity, unsigned rrCounter, bool useRR) const noexcept
    {
        const SampleZone* cand[32];
        int n = 0;
        for (auto& z : zones)
            if (note >= z.lowKey && note <= z.highKey && velocity >= z.lowVel && velocity <= z.highVel && n < 32)
                cand[n++] = &z;
        if (n == 0)
        {
            // nearest root key fallback (ignores velocity)
            const SampleZone* best = nullptr;
            int bestD = 1 << 30;
            for (auto& z : zones)
            {
                const int d = std::abs (z.rootKey - note) * 4 + (z.rrIndex != 0 ? 1 : 0);
                if (d < bestD) { bestD = d; best = &z; }
            }
            return best;
        }
        if (! useRR) { for (int i = 0; i < n; ++i) if (cand[i]->rrIndex == 0) return cand[i]; return cand[0]; }
        return cand[rrCounter % (unsigned) n];
    }

    size_t memoryBytes() const noexcept
    {
        size_t b = 0;
        for (auto& z : zones) b += (z.left.size() + z.right.size()) * sizeof (float);
        return b;
    }
};

using SampleSetPtr = std::shared_ptr<const SampleSet>;

/** Lock-free publication slot. The writer (message/loader thread) swaps pointers; the audio thread
    only reads the raw pointer at block start. Old sets are retired and freed by the writer once
    the audio thread has passed at least two blocks and no voice uses them. */
class SampleSlot
{
public:
    // audio thread
    const SampleSet* acquire() const noexcept { return current.load (std::memory_order_acquire); }

    // writer thread
    void publish (SampleSetPtr s, uint64_t audioBlockCounter)
    {
        const SampleSet* raw = s.get();
        if (owner) retired.push_back ({ owner, audioBlockCounter });
        owner = std::move (s);
        current.store (raw, std::memory_order_release);
    }
    /** Call periodically from the writer thread. */
    void collectGarbage (uint64_t audioBlockCounter)
    {
        for (size_t i = 0; i < retired.size();)
        {
            auto& r = retired[i];
            if (audioBlockCounter >= r.second + 2 && r.first->users.load() == 0)
                retired.erase (retired.begin() + (long) i);
            else
                ++i;
        }
    }
    SampleSetPtr get() const { return owner; }

private:
    std::atomic<const SampleSet*> current { nullptr };
    SampleSetPtr owner;
    std::vector<std::pair<SampleSetPtr, uint64_t>> retired;
};

} // namespace vox
