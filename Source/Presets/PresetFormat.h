// VOXERA – portable, versioned preset format (JSON text). Pure C++17.
//
// {
//   "format": "VOXERA-PRESET", "version": 1,
//   "name": "Glass Choir", "category": "Cinematic Choir", "author": "VOXERA Factory", "tags": "",
//   "params": { "master_vol": -3.0, ... }
// }
// Values are stored by string ID in real (denormalised) units. Unknown IDs are ignored and
// missing IDs fall back to their defaults, so presets stay valid when parameters are added.
#pragma once
#include "../Core/Params.h"
#include <string>
#include <array>

namespace vox
{
constexpr int kPresetFormatVersion = 1;

struct Preset
{
    std::string name = "Init", category = "User", author = "", tags = "";
    int version = kPresetFormatVersion;
    std::array<float, NumParams> values {};

    Preset();                       // all defaults
    void setDefaults();
    void set (int param, float v);  // clamps to the parameter range
    float get (int param) const { return values[(size_t) param]; }
};

std::string presetToJson (const Preset& p);
/** Returns false if the text is not a VOXERA preset. Missing parameters keep their defaults. */
bool presetFromJson (const std::string& text, Preset& out, std::string* error = nullptr);

/** Clamp/snap a value to its parameter definition (ints, bools and choices are rounded). */
float sanitiseValue (int param, float v);
} // namespace vox
