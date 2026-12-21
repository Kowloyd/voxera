// VOXERA – original factory vocal sample content.
// The factory sample sets are rendered procedurally by an offline physical-ish voice model
// (glottal source + jitter/shimmer + aspiration + 5-formant vocal tract, 2x oversampled, ensemble).
// No third-party recordings are used. Users can load their own WAV/AIFF recordings into the user slots.
#pragma once
#include "SampleSet.h"

namespace vox
{
constexpr int kNumFactorySets = 20;

/** Render factory set 'index' (0..19, see choices::sampleSets). Heavy: call from a background thread. */
SampleSetPtr renderFactorySet (int index, double sampleRate = 48000.0);

/** Build a set from a single user recording (mono or stereo). Root key detected from pitch if possible. */
SampleSetPtr makeUserSet (std::string name, std::vector<float> left, std::vector<float> right, double sampleRate,
                          int rootKeyHint = -1);

/** Simple autocorrelation pitch estimate on the middle of the sample; returns Hz or 0. */
float estimatePitchHz (const std::vector<float>& x, double sampleRate);
} // namespace vox
