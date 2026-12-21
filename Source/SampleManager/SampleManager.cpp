#include "SampleManager.h"
#include "../Utilities/Paths.h"

namespace vox
{
SampleManager::SampleManager (Synth& s) : juce::Thread ("VOXERA Sample Loader"), synth (s)
{
    formats.registerBasicFormats(); // WAV, AIFF (+ FLAC/Ogg where available)
    userVersionAtomic[0].store (0); userVersionAtomic[1].store (0);
}

SampleManager::~SampleManager()
{
    signalThreadShouldExit();
    wake.signal();
    stopThread (4000);
}

juce::File SampleManager::getUserSampleFolder() { return paths::userSamples(); }

void SampleManager::requestSets (int a, int b)
{
    const bool changedA = wantA.exchange (a) != a;
    const bool changedB = wantB.exchange (b) != b;
    if (changedA || changedB) wake.signal();
}

bool SampleManager::setUserFile (int slot, const juce::File& file)
{
    slot = juce::jlimit (0, 1, slot);
    if (! file.existsAsFile()) return false;
    {
        std::lock_guard<std::mutex> g (lock);
        userFiles[slot] = file;
    }
    userVersionAtomic[slot].fetch_add (1);
    wake.signal();
    return true;
}

juce::File SampleManager::getUserFile (int slot) const
{
    std::lock_guard<std::mutex> g (lock);
    return userFiles[juce::jlimit (0, 1, slot)];
}

juce::String SampleManager::getStatus() const { std::lock_guard<std::mutex> g (lock); return status; }
juce::String SampleManager::getSetName (int slot) const { std::lock_guard<std::mutex> g (lock); return setNames[slot & 1]; }
std::vector<float> SampleManager::getThumbnail (int slot) const { std::lock_guard<std::mutex> g (lock); return thumbs[slot & 1]; }
float SampleManager::getRootHz (int slot) const { std::lock_guard<std::mutex> g (lock); return rootHz[slot & 1]; }

SampleSetPtr SampleManager::loadUserFile (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (f));
    if (reader == nullptr) return nullptr;
    const auto maxLen = (juce::int64) (reader->sampleRate * 60.0); // cap at 60 s
    const int len = (int) juce::jmin (reader->lengthInSamples, maxLen);
    if (len < 64) return nullptr;
    juce::AudioBuffer<float> buf ((int) juce::jmin (2u, reader->numChannels), len);
    reader->read (&buf, 0, len, 0, true, buf.getNumChannels() > 1);
    std::vector<float> l ((size_t) len), r;
    std::memcpy (l.data(), buf.getReadPointer (0), sizeof (float) * (size_t) len);
    if (buf.getNumChannels() > 1)
    {
        r.resize ((size_t) len);
        std::memcpy (r.data(), buf.getReadPointer (1), sizeof (float) * (size_t) len);
    }
    // normalise to -1 dBFS peak so user material sits with the factory sets
    float pk = 0.0f;
    for (auto v : l) pk = std::max (pk, std::fabs (v));
    for (auto v : r) pk = std::max (pk, std::fabs (v));
    if (pk > 1.0e-6f)
    {
        const float g = 0.89f / pk;
        for (auto& v : l) v *= g;
        for (auto& v : r) v *= g;
    }
    return makeUserSet (f.getFileNameWithoutExtension().toStdString(), std::move (l), std::move (r), reader->sampleRate);
}

SampleSetPtr SampleManager::obtain (int index)
{
    if (index >= kFirstUserSet)
    {
        const int u = index - kFirstUserSet;
        std::lock_guard<std::mutex> g (lock);
        return userSets[u];
    }
    {
        std::lock_guard<std::mutex> g (lock);
        auto it = factoryCache.find (index);
        if (it != factoryCache.end())
        {
            lru.erase (std::remove (lru.begin(), lru.end(), index), lru.end());
            lru.push_back (index);
            return it->second;
        }
        status = "Rendering " + juce::String (choices::sampleSets[index]) + "...";
    }
    auto set = renderFactorySet (index, 48000.0);
    std::lock_guard<std::mutex> g (lock);
    factoryCache[index] = set;
    lru.push_back (index);
    while (lru.size() > 6)
    {
        const int old = lru.front();
        lru.erase (lru.begin());
        if (old != wantA.load() && old != wantB.load()) factoryCache.erase (old); // slot keeps its own reference
    }
    status = {};
    return set;
}

void SampleManager::makeThumbnail (int slot, const SampleSetPtr& s)
{
    std::vector<float> t;
    float hz = 0;
    if (s && ! s->zones.empty())
    {
        // pick the zone closest to middle C for display
        const SampleZone* z = &s->zones.front();
        for (auto& c : s->zones) if (std::abs (c.rootKey - 60) < std::abs (z->rootKey - 60) && c.rrIndex == 0) z = &c;
        const int bins = 400;
        t.assign ((size_t) bins, 0.0f);
        const int len = z->length();
        for (int b = 0; b < bins; ++b)
        {
            const int a = (int) ((juce::int64) len * b / bins), e = (int) ((juce::int64) len * (b + 1) / bins);
            float pk = 0;
            for (int i = a; i < e; ++i) pk = std::max (pk, std::fabs (z->left[(size_t) i]));
            t[(size_t) b] = pk;
        }
        hz = z->rootHz;
    }
    std::lock_guard<std::mutex> g (lock);
    thumbs[slot] = std::move (t);
    rootHz[slot] = hz;
    setNames[slot] = s ? juce::String (s->name) : juce::String ("(no sample)");
}

void SampleManager::run()
{
    while (! threadShouldExit())
    {
        // user files first (they may be referenced by A/B)
        for (int u = 0; u < 2; ++u)
        {
            const auto v = userVersionAtomic[u].load();
            if (v != userVersion[u])
            {
                userVersion[u] = v;
                juce::File f;
                { std::lock_guard<std::mutex> g (lock); f = userFiles[u]; status = "Loading " + f.getFileName() + "..."; }
                auto set = f.existsAsFile() ? loadUserFile (f) : nullptr;
                std::lock_guard<std::mutex> g (lock);
                userSets[u] = set;
                status = set ? juce::String() : juce::String ("Could not read ") + f.getFileName();
            }
        }

        const int a = wantA.load(), b = wantB.load();
        const auto uA = a >= kFirstUserSet ? userVersion[a - kFirstUserSet] : 0u;
        const auto uB = b >= kFirstUserSet ? userVersion[b - kFirstUserSet] : 0u;
        if (a != publishedA || (a >= kFirstUserSet && uA != publishedUserVersion[0][a - kFirstUserSet]))
        {
            auto s = obtain (a);
            synth.sampleSlot (0).publish (s, synth.getBlockCounter());
            makeThumbnail (0, s);
            publishedA = a;
            if (a >= kFirstUserSet) publishedUserVersion[0][a - kFirstUserSet] = uA;
        }
        if (b != publishedB || (b >= kFirstUserSet && uB != publishedUserVersion[1][b - kFirstUserSet]))
        {
            auto s = obtain (b);
            synth.sampleSlot (1).publish (s, synth.getBlockCounter());
            makeThumbnail (1, s);
            publishedB = b;
            if (b >= kFirstUserSet) publishedUserVersion[1][b - kFirstUserSet] = uB;
        }

        synth.sampleSlot (0).collectGarbage (synth.getBlockCounter());
        synth.sampleSlot (1).collectGarbage (synth.getBlockCounter());
        wake.wait (250);
    }
}
} // namespace vox
