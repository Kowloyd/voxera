// VOXERA – MIDI learn / CC mapping (audio thread writes atomics, message thread applies them)
#pragma once
#include <JuceHeader.h>
#include "../Core/Params.h"
#include <atomic>

namespace vox
{
class MidiLearn
{
public:
    MidiLearn() { clearAll(); }

    static bool isReservedCC (int cc) noexcept
    {
        // performance controllers handled natively by the synth (mod wheel, expression, sustain, timbre, mode msgs)
        return cc == 0 || cc == 32 || cc == 1 || cc == 11 || cc == 64 || cc == 74 || cc >= 120;
    }

    // ---- message thread
    void startLearning (int paramIndex) noexcept { learnTarget.store (paramIndex); }
    void cancelLearning() noexcept { learnTarget.store (-1); }
    int learningParam() const noexcept { return learnTarget.load(); }
    void clearParam (int paramIndex) noexcept { for (auto& m : map) if (m.load() == paramIndex) m.store (-1); }
    void clearAll() noexcept { for (auto& m : map) m.store (-1); for (auto& d : dirty) d.store (false); }
    int ccForParam (int paramIndex) const noexcept { for (int c = 0; c < 128; ++c) if (map[c].load() == paramIndex) return c; return -1; }

    /** Apply pending CC values to the host-visible parameters (call from a message-thread timer). */
    void applyPending (juce::AudioProcessorValueTreeState& state, const std::array<juce::RangedAudioParameter*, NumParams>& params)
    {
        juce::ignoreUnused (state);
        for (int c = 0; c < 128; ++c)
        {
            if (! dirty[c].exchange (false)) continue;
            const int p = map[c].load();
            if (p < 0 || p >= NumParams || params[(size_t) p] == nullptr) continue;
            auto* prm = params[(size_t) p];
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, value[c].load()));
            prm->endChangeGesture();
        }
    }

    // ---- audio thread
    void handleCC (int cc, float value01) noexcept
    {
        if (cc < 0 || cc > 127 || isReservedCC (cc)) return;
        const int target = learnTarget.load (std::memory_order_relaxed);
        if (target >= 0)
        {
            for (auto& m : map) if (m.load (std::memory_order_relaxed) == target) m.store (-1, std::memory_order_relaxed);
            map[cc].store (target, std::memory_order_relaxed);
            learnTarget.store (-1, std::memory_order_relaxed);
            learnedFlag.store (true);
        }
        if (map[cc].load (std::memory_order_relaxed) >= 0)
        {
            value[cc].store (value01, std::memory_order_relaxed);
            dirty[cc].store (true, std::memory_order_release);
        }
    }

    bool consumeLearnedFlag() noexcept { return learnedFlag.exchange (false); }

    // ---- persistence: "cc:paramId;cc:paramId"
    juce::String toString() const
    {
        juce::StringArray parts;
        for (int c = 0; c < 128; ++c)
        {
            const int p = map[c].load();
            if (p >= 0 && p < NumParams) parts.add (juce::String (c) + ":" + paramDef (p).id);
        }
        return parts.joinIntoString (";");
    }
    void fromString (const juce::String& s)
    {
        for (auto& m : map) m.store (-1);
        for (auto& part : juce::StringArray::fromTokens (s, ";", ""))
        {
            const int cc = part.upToFirstOccurrenceOf (":", false, false).getIntValue();
            const int p = findParam (part.fromFirstOccurrenceOf (":", false, false).toRawUTF8());
            if (cc >= 0 && cc < 128 && p >= 0) map[cc].store (p);
        }
    }

private:
    std::atomic<int> map[128];
    std::atomic<float> value[128] {};
    std::atomic<bool> dirty[128];
    std::atomic<int> learnTarget { -1 };
    std::atomic<bool> learnedFlag { false };
};
} // namespace vox
