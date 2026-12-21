// VOXERA – analog-style ADSR envelope generator
#pragma once
#include "Common.h"

namespace vox
{
class ADSR
{
public:
    enum class Stage : int { Idle, Attack, Decay, Sustain, Release, Kill };

    void setSampleRate (float sr) noexcept { sampleRate = sr; }

    void setParameters (float a, float d, float s, float r) noexcept
    {
        attack = std::max (a, 0.0005f); decay = std::max (d, 0.001f); sustain = clamp (s, 0.0f, 1.0f);
        release = std::max (r, 0.001f);
        // attack: approach overshoot target (analog RC charge), finish at 1.0
        attackCoeff  = coeff (attack, 0.3f);
        decayCoeff   = coeff (decay, 0.0001f);
        releaseCoeff = coeff (release, 0.0001f);
        attackBase   = (1.0f + kAttackTarget) * (1.0f - attackCoeff);
    }

    void noteOn (bool legato = false) noexcept
    {
        if (legato && stage != Stage::Idle && stage != Stage::Release && stage != Stage::Kill) return;
        stage = Stage::Attack;
    }
    void noteOff() noexcept { if (stage != Stage::Idle && stage != Stage::Kill) stage = Stage::Release; }
    /** Very fast fade used for voice stealing (≈3 ms). */
    void kill() noexcept { if (stage != Stage::Idle) { stage = Stage::Kill; killStep = level / (0.003f * sampleRate + 1.0f); } }
    void resetHard() noexcept { stage = Stage::Idle; level = 0.0f; }

    bool isActive() const noexcept { return stage != Stage::Idle; }
    bool isReleasing() const noexcept { return stage == Stage::Release || stage == Stage::Kill; }
    Stage getStage() const noexcept { return stage; }
    float getLevel() const noexcept { return level; }

    inline float tick() noexcept
    {
        switch (stage)
        {
            case Stage::Idle: return 0.0f;
            case Stage::Attack:
                level = attackBase + level * attackCoeff;
                if (level >= 1.0f) { level = 1.0f; stage = Stage::Decay; }
                break;
            case Stage::Decay:
                level = sustain + (level - sustain) * decayCoeff;
                if (level - sustain < 1.0e-4f) { level = sustain; stage = Stage::Sustain; }
                break;
            case Stage::Sustain:
                level += (sustain - level) * 0.001f; // follow sustain changes smoothly
                break;
            case Stage::Release:
                level *= releaseCoeff;
                if (level < 1.0e-4f) { level = 0.0f; stage = Stage::Idle; }
                break;
            case Stage::Kill:
                level -= killStep;
                if (level <= 0.0f) { level = 0.0f; stage = Stage::Idle; }
                break;
        }
        return level;
    }

    /** Advance n samples, returning the level at the end (control-rate use). */
    inline float advance (int n) noexcept { float v = level; for (int i = 0; i < n; ++i) v = tick(); return v; }

private:
    static constexpr float kAttackTarget = 0.3f;
    float coeff (float seconds, float ratio) const noexcept
    {
        // time-constant such that the curve reaches 'ratio' in 'seconds'
        return std::exp (-std::log ((1.0f + ratio) / ratio) / (seconds * sampleRate));
    }

    float sampleRate = 48000.0f;
    float attack = 0.01f, decay = 0.3f, sustain = 0.8f, release = 0.3f;
    float attackCoeff = 0.0f, decayCoeff = 0.0f, releaseCoeff = 0.0f, attackBase = 0.0f, killStep = 0.0f;
    float level = 0.0f;
    Stage stage = Stage::Idle;
};
} // namespace vox
