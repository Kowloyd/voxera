// VOXERA – preset browser model: 500 generated factory presets + user preset files
#pragma once
#include <JuceHeader.h>
#include "PresetFormat.h"
#include "FactoryPresets.h"

namespace vox
{
class PresetManager
{
public:
    static constexpr int kMaxUserPresets = 500;
    static constexpr const char* kExtension = ".voxpreset";

    struct Entry
    {
        juce::String name, category;
        bool factory = true;
        int factoryIndex = -1;
        juce::File file;
        bool favourite = false;
        juce::String key() const { return factory ? "F:" + juce::String (factoryIndex) : "U:" + file.getFileName(); }
    };

    PresetManager (juce::AudioProcessorValueTreeState& state, std::array<juce::RangedAudioParameter*, NumParams>& params);

    void refresh();                                  // rescan user folder
    const juce::Array<Entry>& all() const noexcept { return entries; }
    juce::Array<int> filtered (const juce::String& search, const juce::String& category) const;
    juce::StringArray categories() const;            // "All", factory categories, "User", "Favourites"

    bool load (int entryIndex);
    bool loadFactory (int factoryIndex);
    void loadInit();
    bool next (int direction);                       // +1 / -1 within the full list

    Preset capture (const juce::String& name, const juce::String& category) const;
    void apply (const Preset& p);

    // user preset operations; return an error message or empty on success
    juce::String saveUser (const juce::String& name, const juce::String& category, bool overwrite);
    juce::String rename (int entryIndex, const juce::String& newName);
    juce::String remove (int entryIndex);
    juce::String duplicate (int entryIndex);
    juce::String importFile (const juce::File& f);
    juce::String exportEntry (int entryIndex, const juce::File& dest);
    void toggleFavourite (int entryIndex);

    int currentIndex() const noexcept { return current; }
    juce::String currentName() const { return currentPresetName; }
    void setCurrentName (const juce::String& n) { currentPresetName = n; }
    bool isDirty() const;

    static juce::String sanitiseFileName (const juce::String& n);

private:
    void loadFavourites();
    void saveFavourites() const;
    int findEntryByFile (const juce::File& f) const;

    juce::AudioProcessorValueTreeState& apvts;
    std::array<juce::RangedAudioParameter*, NumParams>& params;
    juce::Array<Entry> entries;
    juce::StringArray favourites;
    int current = -1;
    juce::String currentPresetName { "Init" };
    Preset loadedSnapshot;
};
} // namespace vox
