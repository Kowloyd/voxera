// VOXERA – 500 original factory presets, generated deterministically from category archetypes.
// Presets are not stored as files, so an installer/update can never overwrite or corrupt them;
// they are rebuilt identically on every machine. User presets are separate files.
#pragma once
#include "PresetFormat.h"

namespace vox
{
constexpr int kNumFactoryPresets = 500;
constexpr int kNumFactoryCategories = 15;
extern const char* const factoryCategories[kNumFactoryCategories];

int factoryCategoryOf (int index) noexcept;
Preset makeFactoryPreset (int index);
} // namespace vox
