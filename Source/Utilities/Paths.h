// VOXERA – on-disk layout. User data lives outside the plug-in bundle so that installs and
// updates never touch it:
//   <app data>/VOXERA/User Presets   *.voxpreset (JSON)
//   <app data>/VOXERA/User Samples   WAV / AIFF / FLAC
//   <app data>/VOXERA/Config         favourites, settings
// <app data> = ~/Library/Application Support (macOS), %APPDATA% (Windows), ~/.config (Linux)
#pragma once
#include <JuceHeader.h>

namespace vox::paths
{
inline juce::File root()
{
   #if JUCE_MAC
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Application Support");
   #else
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #endif
    auto d = base.getChildFile ("VOXERA");
    d.createDirectory();
    return d;
}
inline juce::File sub (const char* name) { auto d = root().getChildFile (name); d.createDirectory(); return d; }
inline juce::File userPresets() { return sub ("User Presets"); }
inline juce::File userSamples() { return sub ("User Samples"); }
inline juce::File config()      { return sub ("Config"); }
} // namespace vox::paths
