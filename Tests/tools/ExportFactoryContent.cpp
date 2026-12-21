// VOXERA – developer tool: writes the generated factory content to disk for inspection or archiving.
//   VoxeraExportFactory <out-dir>
//     <out-dir>/Presets/<Category>/<Name>.voxpreset   (500 JSON presets)
//     <out-dir>/Samples/<Set>/<root>_v<layer>_rr<n>.wav  (20 rendered vocal sets, 24-bit stereo 48 kHz)
#include "Presets/FactoryPresets.h"
#include "Engines/VocalSampleEngine/VocalRenderer.h"
#include <cstdio>
#include <string>
#include <filesystem>
#include <fstream>

using namespace vox;
namespace fs = std::filesystem;

static void writeWav24 (const fs::path& p, const SampleZone& z)
{
    std::ofstream f (p, std::ios::binary);
    const uint32_t n = (uint32_t) z.left.size(), sr = (uint32_t) z.sampleRate, bytes = n * 6;
    auto w32 = [&] (uint32_t v) { f.write ((const char*) &v, 4); };
    auto w16 = [&] (uint16_t v) { f.write ((const char*) &v, 2); };
    f.write ("RIFF", 4); w32 (36 + bytes); f.write ("WAVEfmt ", 8); w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 6); w16 (6); w16 (24);
    f.write ("data", 4); w32 (bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (int c = 0; c < 2; ++c)
        {
            const float v = c == 0 ? z.left[i] : (z.stereo() ? z.right[i] : z.left[i]);
            const int32_t s = (int32_t) std::lround (std::max (-1.0f, std::min (1.0f, v)) * 8388607.0f);
            const char b[3] = { (char) (s & 0xff), (char) ((s >> 8) & 0xff), (char) ((s >> 16) & 0xff) };
            f.write (b, 3);
        }
}

int main (int argc, char** argv)
{
    const fs::path out = argc > 1 ? argv[1] : "VOXERA_Factory";
    for (int i = 0; i < kNumFactoryPresets; ++i)
    {
        const Preset p = makeFactoryPreset (i);
        const fs::path dir = out / "Presets" / p.category;
        fs::create_directories (dir);
        std::ofstream (dir / (p.name + ".voxpreset")) << presetToJson (p);
    }
    std::printf ("wrote %d presets\n", kNumFactoryPresets);
    for (int s = 0; s < kNumFactorySets; ++s)
    {
        auto set = renderFactorySet (s);
        const fs::path dir = out / "Samples" / set->name;
        fs::create_directories (dir);
        for (auto& z : set->zones)
            writeWav24 (dir / (std::to_string (z.rootKey) + "_v" + std::to_string (z.lowVel > 0 ? 2 : 1) + "_rr" + std::to_string (z.rrIndex + 1) + ".wav"), z);
        std::printf ("wrote set %s (%zu zones)\n", set->name.c_str(), set->zones.size());
    }
    return 0;
}
