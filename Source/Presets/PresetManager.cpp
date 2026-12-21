#include "PresetManager.h"
#include "../Utilities/Paths.h"

namespace vox
{
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s, std::array<juce::RangedAudioParameter*, NumParams>& p)
    : apvts (s), params (p)
{
    loadFavourites();
    refresh();
}

juce::String PresetManager::sanitiseFileName (const juce::String& n)
{
    auto s = n.trim().retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-.()");
    if (s.isEmpty()) s = "Untitled";
    return s.substring (0, 64);
}

void PresetManager::loadFavourites()
{
    auto f = paths::config().getChildFile ("favourites.txt");
    favourites.clear();
    if (f.existsAsFile()) favourites.addLines (f.loadFileAsString());
    favourites.removeEmptyStrings();
}

void PresetManager::saveFavourites() const
{
    paths::config().getChildFile ("favourites.txt").replaceWithText (favourites.joinIntoString ("\n"));
}

void PresetManager::refresh()
{
    const juce::String currentKey = juce::isPositiveAndBelow (current, entries.size()) ? entries[current].key() : juce::String();
    entries.clearQuick();
    for (int i = 0; i < kNumFactoryPresets; ++i)
    {
        const Preset p = makeFactoryPreset (i);
        Entry e;
        e.name = p.name; e.category = p.category; e.factory = true; e.factoryIndex = i;
        entries.add (e);
    }
    juce::Array<juce::File> files = paths::userPresets().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExtension);
    files.sort();
    for (auto& f : files)
    {
        Preset p;
        if (! presetFromJson (f.loadFileAsString().toStdString(), p)) continue;
        Entry e;
        e.name = f.getFileNameWithoutExtension();
        e.category = p.category.empty() ? "User" : juce::String (p.category);
        e.factory = false; e.file = f;
        entries.add (e);
    }
    for (auto& e : entries) e.favourite = favourites.contains (e.key());
    current = -1;
    for (int i = 0; i < entries.size(); ++i) if (entries[i].key() == currentKey) current = i;
}

juce::StringArray PresetManager::categories() const
{
    juce::StringArray c { "All", "Favourites", "User" };
    for (auto* n : factoryCategories) c.add (n);
    return c;
}

juce::Array<int> PresetManager::filtered (const juce::String& search, const juce::String& category) const
{
    juce::Array<int> out;
    const auto q = search.trim().toLowerCase();
    for (int i = 0; i < entries.size(); ++i)
    {
        const auto& e = entries.getReference (i);
        if (category == "Favourites" && ! e.favourite) continue;
        if (category == "User" && e.factory) continue;
        if (category.isNotEmpty() && category != "All" && category != "Favourites" && category != "User" && e.category != category) continue;
        if (q.isNotEmpty() && ! e.name.toLowerCase().contains (q) && ! e.category.toLowerCase().contains (q)) continue;
        out.add (i);
    }
    return out;
}

Preset PresetManager::capture (const juce::String& name, const juce::String& category) const
{
    Preset p;
    for (int i = 0; i < NumParams; ++i)
        if (auto* prm = params[(size_t) i]) p.values[(size_t) i] = prm->convertFrom0to1 (prm->getValue());
    p.name = name.toStdString();
    p.category = category.toStdString();
    p.author = "User";
    return p;
}

void PresetManager::apply (const Preset& p)
{
    for (int i = 0; i < NumParams; ++i)
        if (auto* prm = params[(size_t) i])
        {
            const float v01 = prm->convertTo0to1 (p.values[(size_t) i]);
            if (std::abs (prm->getValue() - v01) > 1.0e-6f)
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (v01);
                prm->endChangeGesture();
            }
        }
    currentPresetName = juce::String (p.name);
    loadedSnapshot = p;
    juce::ignoreUnused (apvts);
}

bool PresetManager::isDirty() const
{
    for (int i = 0; i < NumParams; ++i)
        if (auto* prm = params[(size_t) i])
            if (std::abs (prm->convertFrom0to1 (prm->getValue()) - loadedSnapshot.values[(size_t) i]) > 1.0e-4f * std::max (1.0f, std::abs (loadedSnapshot.values[(size_t) i])))
                return true;
    return false;
}

bool PresetManager::loadFactory (int factoryIndex)
{
    if (! juce::isPositiveAndBelow (factoryIndex, kNumFactoryPresets)) return false;
    apply (makeFactoryPreset (factoryIndex));
    current = factoryIndex; // factory entries come first
    return true;
}

void PresetManager::loadInit()
{
    Preset p; p.name = "Init";
    apply (p);
    current = -1;
}

bool PresetManager::load (int idx)
{
    if (! juce::isPositiveAndBelow (idx, entries.size())) return false;
    const auto& e = entries.getReference (idx);
    if (e.factory) return loadFactory (e.factoryIndex);
    Preset p;
    std::string err;
    if (! presetFromJson (e.file.loadFileAsString().toStdString(), p, &err)) return false;
    p.name = e.name.toStdString();
    apply (p);
    current = idx;
    return true;
}

bool PresetManager::next (int dir)
{
    if (entries.isEmpty()) return false;
    int n = current < 0 ? (dir > 0 ? 0 : entries.size() - 1) : (current + dir + entries.size()) % entries.size();
    return load (n);
}

int PresetManager::findEntryByFile (const juce::File& f) const
{
    for (int i = 0; i < entries.size(); ++i) if (! entries[i].factory && entries[i].file == f) return i;
    return -1;
}

juce::String PresetManager::saveUser (const juce::String& name, const juce::String& category, bool overwrite)
{
    const auto clean = sanitiseFileName (name);
    auto f = paths::userPresets().getChildFile (clean + kExtension);
    if (f.existsAsFile() && ! overwrite) return "exists";
    int userCount = 0;
    for (auto& e : entries) if (! e.factory) ++userCount;
    if (! f.existsAsFile() && userCount >= kMaxUserPresets) return "The user bank is full (" + juce::String (kMaxUserPresets) + " presets).";
    Preset p = capture (clean, category.isEmpty() ? juce::String ("User") : category);
    if (! f.replaceWithText (juce::String (presetToJson (p)))) return "Could not write " + f.getFullPathName();
    refresh();
    current = findEntryByFile (f);
    currentPresetName = clean;
    loadedSnapshot = p;
    return {};
}

juce::String PresetManager::rename (int idx, const juce::String& newName)
{
    if (! juce::isPositiveAndBelow (idx, entries.size()) || entries[idx].factory) return "Factory presets cannot be renamed.";
    const auto f = entries[idx].file;
    const auto dest = paths::userPresets().getChildFile (sanitiseFileName (newName) + kExtension);
    if (dest.exists()) return "A preset with that name already exists.";
    const bool wasFav = entries[idx].favourite;
    if (! f.moveFileTo (dest)) return "Rename failed.";
    if (wasFav) { favourites.removeString ("U:" + f.getFileName()); favourites.add ("U:" + dest.getFileName()); saveFavourites(); }
    refresh();
    if (current < 0) current = findEntryByFile (dest);
    if (findEntryByFile (dest) == current) currentPresetName = dest.getFileNameWithoutExtension();
    return {};
}

juce::String PresetManager::remove (int idx)
{
    if (! juce::isPositiveAndBelow (idx, entries.size()) || entries[idx].factory) return "Factory presets cannot be deleted.";
    const auto f = entries[idx].file;
    if (! f.moveToTrash() && ! f.deleteFile()) return "Delete failed.";
    favourites.removeString ("U:" + f.getFileName());
    saveFavourites();
    refresh();
    return {};
}

juce::String PresetManager::duplicate (int idx)
{
    if (! juce::isPositiveAndBelow (idx, entries.size())) return "Nothing selected.";
    Preset p;
    const auto& e = entries.getReference (idx);
    if (e.factory) p = makeFactoryPreset (e.factoryIndex);
    else if (! presetFromJson (e.file.loadFileAsString().toStdString(), p)) return "Could not read preset.";
    juce::String base = e.name + " Copy";
    auto dest = paths::userPresets().getChildFile (sanitiseFileName (base) + kExtension);
    for (int n = 2; dest.exists() && n < 1000; ++n) dest = paths::userPresets().getChildFile (sanitiseFileName (base + " " + juce::String (n)) + kExtension);
    p.name = dest.getFileNameWithoutExtension().toStdString();
    if (p.category.empty() || e.factory) p.category = e.category.toStdString();
    if (! dest.replaceWithText (juce::String (presetToJson (p)))) return "Could not write copy.";
    refresh();
    return {};
}

juce::String PresetManager::importFile (const juce::File& f)
{
    Preset p;
    std::string err;
    if (! presetFromJson (f.loadFileAsString().toStdString(), p, &err)) return "Not a VOXERA preset: " + juce::String (err);
    auto dest = paths::userPresets().getChildFile (sanitiseFileName (f.getFileNameWithoutExtension()) + kExtension);
    for (int n = 2; dest.exists() && n < 1000; ++n) dest = paths::userPresets().getChildFile (sanitiseFileName (f.getFileNameWithoutExtension() + " " + juce::String (n)) + kExtension);
    if (! dest.replaceWithText (juce::String (presetToJson (p)))) return "Import failed.";
    refresh();
    return {};
}

juce::String PresetManager::exportEntry (int idx, const juce::File& dest)
{
    if (! juce::isPositiveAndBelow (idx, entries.size())) return "Nothing selected.";
    const auto& e = entries.getReference (idx);
    Preset p;
    if (e.factory) p = makeFactoryPreset (e.factoryIndex);
    else if (! presetFromJson (e.file.loadFileAsString().toStdString(), p)) return "Could not read preset.";
    auto out = dest.hasFileExtension (kExtension) ? dest : dest.withFileExtension (kExtension);
    return out.replaceWithText (juce::String (presetToJson (p))) ? juce::String() : juce::String ("Export failed.");
}

void PresetManager::toggleFavourite (int idx)
{
    if (! juce::isPositiveAndBelow (idx, entries.size())) return;
    auto& e = entries.getReference (idx);
    e.favourite = ! e.favourite;
    if (e.favourite) favourites.addIfNotAlreadyThere (e.key()); else favourites.removeString (e.key());
    saveFavourites();
}
} // namespace vox
