#include "FactoryPresets.h"
#include "../DSP/Common.h"
#include <string>
#include <initializer_list>

namespace vox
{
const char* const factoryCategories[kNumFactoryCategories] = {
    "Vocal Pads", "Cinematic Choir", "Ethereal Voices", "Analog Vocals", "Vintage Vocal Synths",
    "Vocal Textures", "Atmospheric", "Dark Cinematic", "Experimental", "Rhythmic Vocals",
    "Hybrid Synths", "Ambient", "Electronic", "Sound Design", "Motion Textures" };

// 5 categories × 34 + 10 × 33 = 500
static int categoryStart (int c) { return c < 5 ? c * 34 : 170 + (c - 5) * 33; }
static int categorySize (int c) { return c < 5 ? 34 : 33; }

int factoryCategoryOf (int index) noexcept
{
    for (int c = kNumFactoryCategories - 1; c >= 0; --c) if (index >= categoryStart (c)) return c;
    return 0;
}

#define VOX_SITE __COUNTER__

namespace
{
// sample set indices (see choices::sampleSets)
enum Set { FAh = 0, FOh, FOo, FEe, FUh, MAh, MOh, MOo, MEe, MUh, MixedChoir, FemChoir, MaleChoir, Solo, Breath,
           Whisper, Texture, Cinematic, Ethereal, Experimental };

const char* const adjectives[kNumFactoryCategories][12] = {
    { "Velvet", "Silver", "Warm", "Soft", "Glass", "Amber", "Hollow", "Distant", "Silken", "Pale", "Gentle", "Lucid" },
    { "Grand", "Ancient", "Iron", "Solemn", "Rising", "Eternal", "Northern", "Cathedral", "Titan", "Sacred", "Epic", "Last" },
    { "Celestial", "Floating", "Astral", "Halo", "Weightless", "Lunar", "Crystal", "Faint", "Angelic", "Misty", "Opal", "Aurora" },
    { "Analog", "Buzzing", "Tube", "Circuit", "Warm", "Ladder", "Rubber", "Wired", "Hum", "Patch", "Voltage", "Diode" },
    { "Retro", "Cassette", "Eighties", "Vintage", "Chrome", "Neon", "Polaroid", "Arcade", "Memory", "Faded", "Tape", "Disco" },
    { "Grainy", "Woven", "Breathing", "Granular", "Dusty", "Fibrous", "Whispered", "Murmur", "Paper", "Sand", "Torn", "Fragile" },
    { "Drifting", "Endless", "Open", "Cloud", "Ocean", "Vapor", "Polar", "Horizon", "Fog", "Wide", "Slow", "Glacial" },
    { "Shadow", "Black", "Grim", "Abyss", "Doom", "Obsidian", "Hollow", "Cold", "Ritual", "Midnight", "Ashen", "Haunted" },
    { "Broken", "Mutant", "Glitched", "Alien", "Fractal", "Twisted", "Strange", "Quantum", "Melted", "Inverted", "Static", "Odd" },
    { "Chopped", "Pulse", "Gated", "Stutter", "Syncopated", "Bouncing", "Clock", "Step", "Tight", "Shuffle", "Machine", "Rolling" },
    { "Hybrid", "Fusion", "Dual", "Layered", "Prism", "Split", "Twin", "Blend", "Compound", "Merged", "Bright", "Wide" },
    { "Still", "Quiet", "Calm", "Breathing", "Dawn", "Mellow", "Hazy", "Blue", "Sleeping", "Tender", "Inner", "Floating" },
    { "Neon", "Digital", "Club", "Laser", "Punchy", "Electric", "Sharp", "Hyper", "Synthetic", "Night", "Future", "Bass" },
    { "Riser", "Falling", "Sweep", "Impact", "Morphing", "Tension", "Portal", "Signal", "Warp", "Engine", "Siren", "Shift" },
    { "Moving", "Turning", "Swirling", "Orbiting", "Rippling", "Flowing", "Spinning", "Shifting", "Waving", "Tidal", "Pulsing", "Circling" } };

const char* const nouns[kNumFactoryCategories][17] = {
    { "Choir", "Pad", "Voices", "Breath", "Veil", "Hymn", "Air", "Bloom", "Haze", "Glow", "Song", "Cloud", "Room", "Sigh", "Light", "Field", "Wave" },
    { "Legion", "Requiem", "Chant", "Temple", "Anthem", "Throne", "Empire", "Overture", "Saga", "Monolith", "Choir", "Gate", "Oath", "Exodus", "Crown", "Vigil", "Dawn" },
    { "Spirits", "Halo", "Sirens", "Dream", "Echoes", "Nymph", "Light", "Mist", "Prayer", "Aura", "Garden", "Wings", "Stars", "Veil", "Lullaby", "Ghost", "Glimmer" },
    { "Vox", "Vowel", "Throat", "Formant", "Mouth", "Larynx", "Talker", "Speaker", "Oscillator", "Lead", "Voice", "Box", "Wah", "Organ", "Robot", "Duet", "Tone" },
    { "Vox Keys", "Choir Keys", "Memory", "Strings", "Ensemble", "Chorus", "Machine", "Sampler", "Boy", "Girl", "Romance", "Station", "Tapes", "Hits", "Ballad", "Keys", "Album" },
    { "Grains", "Threads", "Texture", "Fabric", "Dust", "Murmurs", "Pages", "Lungs", "Static", "Particles", "Sand", "Whispers", "Fibers", "Leaves", "Moths", "Shards", "Silk" },
    { "Sky", "Plains", "Atmosphere", "Ice", "Sea", "Space", "Clouds", "Aurora", "Desert", "Coast", "Mountains", "Weather", "Breeze", "Tundra", "Expanse", "Valley", "Shore" },
    { "Monastery", "Omen", "Crypt", "Prophecy", "Descent", "Fog", "Hollow", "Ritual", "Abyss", "Bells", "Tomb", "Chamber", "Signal", "Tide", "Pit", "Order", "Swarm" },
    { "Organism", "Machine", "Transmission", "Error", "Specimen", "Anomaly", "Device", "Parasite", "Circuit", "Mutation", "Entity", "Artifact", "Reactor", "Bug", "Static", "Virus", "Echo" },
    { "Chops", "Groove", "Pulse", "Steps", "Loop", "Bounce", "Patterns", "Beats", "Sequence", "Rhythm", "Gate", "Ticks", "Roll", "Shuffle", "Motion", "Engine", "Swing" },
    { "Stack", "Layers", "Fusion", "Hybrid", "Lead", "Pad", "Keys", "Matrix", "Prism", "Spectrum", "Alloy", "Blend", "Engine", "Sunrise", "Pulse", "Arc", "Core" },
    { "Morning", "Sleep", "Pond", "Lanterns", "Moss", "Rain", "Embers", "Clouds", "Window", "Snow", "Field", "Hush", "Meadow", "Tides", "Haze", "Lake", "Rest" },
    { "Stab", "Pluck", "Hook", "Chop", "Lead", "Bass", "Keys", "Arp", "Riff", "Bounce", "Hit", "Zap", "Drop", "Sync", "Club", "Pulse", "Line" },
    { "Riser", "Downer", "Sweep", "Whoosh", "Boom", "Portal", "Alarm", "Drone", "Flyby", "Transition", "Burst", "Ramp", "Wind", "Engine", "Collapse", "Lift", "Tunnel" },
    { "Currents", "Spiral", "Wheel", "Orbit", "Ripples", "Flow", "Carousel", "Pendulum", "Vortex", "Tide", "Waves", "Loops", "Drift", "Cycle", "Rotor", "Helix", "Shapes" } };

struct Gen
{
    Preset p;
    Rng r;
    int slot = 0;
    explicit Gen (uint32_t seed) : r (seed * 2654435761u + 0x51ED27u), base (seed * 0x27D4EB2Fu + 0x165667B1u) { for (int i = 0; i < 4; ++i) r.next(); }

    // Draws used inside one statement are keyed by call site (__COUNTER__) and per-site occurrence, so the
    // result does not depend on the compiler's (unspecified) order of evaluating function arguments.
    // This keeps all 500 presets bit-identical on Clang, GCC and MSVC.
    uint32_t base = 1;
    uint16_t siteCount[4096] {};
    float keyed (int site)
    {
        uint32_t h = base ^ (0x9E3779B9u * (uint32_t) (site + 1)) ^ (0x85EBCA6Bu * (uint32_t) (siteCount[site & 4095]++ + 1));
        h ^= h >> 16; h *= 0x7FEB352Du; h ^= h >> 15; h *= 0x846CA68Bu; h ^= h >> 16;
        return (float) (h >> 8) * (1.0f / 16777216.0f);
    }
    int keyedRange (int site, int n) { return n <= 1 ? 0 : std::min (n - 1, (int) (keyed (site) * (float) n)); }
    float U (int site, float a, float b) { return a + (b - a) * keyed (site); }
    int Ri (int site, int a, int b) { return a + keyedRange (site, b - a + 1); }
    bool C (int site, float prob) { return keyed (site) < prob; }
    template <typename T, size_t N> T pick (int site, const T (&arr)[N]) { return arr[(size_t) keyedRange (site, (int) N)]; }
    int pickI (int site, std::initializer_list<int> l) { return *(l.begin() + keyedRange (site, (int) l.size())); }
    float pickF (int site, std::initializer_list<float> l) { return *(l.begin() + keyedRange (site, (int) l.size())); }
    // sequential draws (only used where evaluation order is fully sequenced)
    float U (float a, float b) { return a + (b - a) * r.uni(); }
    int Ri (int a, int b) { return a + r.range (b - a + 1); }
    bool C (float prob) { return r.uni() < prob; }
    template <typename T, size_t N> T pick (const T (&arr)[N]) { return arr[(size_t) r.range ((int) N)]; }
    int pickI (std::initializer_list<int> l) { return *(l.begin() + r.range ((int) l.size())); }
    float pickF (std::initializer_list<float> l) { return *(l.begin() + r.range ((int) l.size())); }
    void s (int param, float v) { p.set (param, v); }
    void mod (int src, int dst, float amt, bool uni = false, int curve = 0)
    {
        if (slot >= kNumModSlots) return;
        s (modParam (slot, Mod1_Src), (float) src); s (modParam (slot, Mod1_Dst), (float) dst);
        s (modParam (slot, Mod1_Amt), amt); s (modParam (slot, Mod1_Pol), uni ? 1.0f : 0.0f);
        s (modParam (slot, Mod1_Curve), (float) curve); s (modParam (slot, Mod1_On), 1.0f);
        ++slot;
    }
    void engine (int e, bool on, float vol = -6, float pan = 0, float width = 1, int oct = 0, int semi = 0, float fine = 0)
    {
        s (engineParam (e, E1_On), on ? 1.0f : 0.0f); s (engineParam (e, E1_Vol), vol); s (engineParam (e, E1_Pan), pan);
        s (engineParam (e, E1_Width), width); s (engineParam (e, E1_Oct), (float) oct); s (engineParam (e, E1_Semi), (float) semi);
        s (engineParam (e, E1_Fine), fine);
    }
    void filter (int e, int type, float cutoff, float reso, float env = 0, float key = 0.3f, float drive = 0, float vel = 0)
    {
        s (engineParam (e, E1_FType), (float) type); s (engineParam (e, E1_Cutoff), cutoff); s (engineParam (e, E1_Reso), reso);
        s (engineParam (e, E1_EnvAmt), env); s (engineParam (e, E1_KeyTrk), key); s (engineParam (e, E1_Drive), drive);
        s (engineParam (e, E1_VelAmt), vel);
    }
    void amp (float a, float d, float su, float rel) { s (AmpLink, 1); s (AmpA, a); s (AmpD, d); s (AmpS, su); s (AmpR, rel); }
    void ampE (int e, float a, float d, float su, float rel)
    {
        s (AmpLink, 0);
        s (engineParam (e, E1_A), a); s (engineParam (e, E1_D), d); s (engineParam (e, E1_S), su); s (engineParam (e, E1_R), rel);
    }
    void env (int n, float a, float d, float su, float rel)
    {
        s (envParam (n, Env1_A), a); s (envParam (n, Env1_D), d); s (envParam (n, Env1_S), su); s (envParam (n, Env1_R), rel);
    }
    void lfo (int n, int wave, float rate, bool sync = false, int div = 7, bool retrig = false, float fade = 0, float stereo = 0)
    {
        s (lfoParam (n, Lfo1_Wave), (float) wave); s (lfoParam (n, Lfo1_Rate), rate); s (lfoParam (n, Lfo1_Sync), sync ? 1.f : 0.f);
        s (lfoParam (n, Lfo1_Div), (float) div); s (lfoParam (n, Lfo1_Retrig), retrig ? 1.f : 0.f); s (lfoParam (n, Lfo1_Fade), fade);
        s (lfoParam (n, Lfo1_Stereo), stereo);
    }
    void customSteps()
    {
        for (int k = 0; k < kLfoCustomSteps; ++k)
            for (int l = 0; l < kNumLfos; ++l) s (lfoParam (l, Lfo1_S1 + k), std::round (U (-1, 1) * 4.0f) / 4.0f);
    }
    void sampler (int setA, int setB = -1, float blend = 0, int mode = 0)
    {
        s (SmpSet, (float) setA); s (SmpSetB, (float) (setB < 0 ? setA : setB)); s (SmpBlend, blend); s (SmpMode, (float) mode);
    }
    void formant (float x, float y, float breath = 0.15f, float move = 0.1f, float ens = 0)
    {
        s (FmX, x); s (FmY, y); s (FmBreath, breath); s (FmMove, move); s (FmEnsemble, ens);
    }
    void allFxOff()
    {
        for (int id : { RvbOn, DlyOn, TdlOn, ChoOn, FlaOn, PhaOn, SatOn, DstOn, CrsOn, StuOn, GliOn, DrfOn, WidOn, EqOn, CmpOn, GrnOn }) s (id, 0);
    }
    void reverb (int type, float mix, float size, float decay, float damp = 0.45f, float pre = 15)
    {
        s (RvbOn, 1); s (RvbType, (float) type); s (RvbMix, mix); s (RvbSize, size); s (RvbDecay, decay); s (RvbDamp, damp); s (RvbPre, pre);
    }
    void delay (float mix, int div, float fb, bool pp = true, float tone = 0.6f)
    {
        s (DlyOn, 1); s (DlyMix, mix); s (DlySync, 1); s (DlyDiv, (float) div); s (DlyFb, fb); s (DlyPP, pp ? 1.f : 0.f); s (DlyTone, tone);
    }
    void seqRandom (float density, bool ratchets)
    {
        for (int k = 0; k < kNumSeqSteps; ++k)
        {
            s (seqParam (k, Seq_V1), C (density) ? std::round (U (-1, 1) * 8.0f) / 8.0f : 0.0f);
            s (seqParam (k, Seq_P1), C (0.8f) ? 1.0f : U (0.4f, 0.9f));
            s (seqParam (k, Seq_R1), ratchets && C (0.18f) ? (float) Ri (2, 4) : 1.0f);
        }
    }
};

// ------------------------------------------------------------------------- shared building blocks
void basePad (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.25f, 1.4f), g.U (VOX_SITE, 0.8f, 2.5f), g.U (VOX_SITE, 0.7f, 1.0f), g.U (VOX_SITE, 1.4f, 4.0f));
    g.s (Polyphony, 16);
    g.s (Spread, g.U (VOX_SITE, 0.3f, 0.8f));
    g.s (WidOn, 1); g.s (WidWidth, g.U (VOX_SITE, 1.05f, 1.4f));
}

void vibratoOnWheel (Gen& g, int lfoIndex)
{
    // natural delayed vibrato + mod wheel opens the vowel
    g.lfo (lfoIndex, 0, g.U (VOX_SITE, 4.6f, 6.0f), false, 7, true, g.U (VOX_SITE, 0.2f, 0.8f));
    g.mod (SrcLfo1 + lfoIndex, DstPitch, g.U (VOX_SITE, 0.004f, 0.012f));
    g.mod (SrcModWheel, DstFormantX, g.U (VOX_SITE, 0.2f, 0.5f), true);
}

// ------------------------------------------------------------------------- category archetypes
void vocalPads (Gen& g)
{
    basePad (g);
    const int sets[] = { FAh, FOh, FOo, FemChoir, Ethereal, MixedChoir, FUh, Solo };
    const int a = g.pick (VOX_SITE, sets), b = g.pick (VOX_SITE, sets);
    g.engine (1, true, g.U (VOX_SITE, -8, -3), 0, g.U (VOX_SITE, 0.9f, 1.4f));
    g.sampler (a, b, g.C (VOX_SITE, 0.5f) ? g.U (VOX_SITE, 0.2f, 0.7f) : 0.0f, g.C (VOX_SITE, 0.25f) ? 2 : 0);
    g.filter (1, g.C (VOX_SITE, 0.7f) ? 1 : 0, g.U (VOX_SITE, 2500, 9000), g.U (VOX_SITE, 0.05f, 0.3f), g.U (VOX_SITE, 0.0f, 0.3f));
    const bool analog = g.C (VOX_SITE, 0.7f);
    g.engine (0, analog, g.U (VOX_SITE, -18, -9), 0, 1, g.C (VOX_SITE, 0.3f) ? -1 : 0);
    g.s (Osc1Wave, (float) g.pickI (VOX_SITE, { 2, 1, 4, 5 })); g.s (Osc1Shape, g.U (VOX_SITE, 0.2f, 0.8f));
    g.s (Osc2Wave, (float) g.Ri (VOX_SITE, 0, 2)); g.s (Osc2Fine, g.U (VOX_SITE, 4, 14)); g.s (UniVoices, (float) g.Ri (VOX_SITE, 1, 4)); g.s (UniDetune, g.U (VOX_SITE, 0.1f, 0.4f));
    g.filter (0, 1, g.U (VOX_SITE, 800, 3500), g.U (VOX_SITE, 0.1f, 0.4f), g.U (VOX_SITE, 0.1f, 0.4f));
    g.engine (2, g.C (VOX_SITE, 0.35f), g.U (VOX_SITE, -16, -9));
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.5f, 0.9f), g.U (VOX_SITE, 0.1f, 0.4f), g.U (VOX_SITE, 0.1f, 0.4f), g.U (VOX_SITE, 0, 0.6f));
    g.lfo (0, 0, g.U (VOX_SITE, 0.05f, 0.4f), false, 7, false, 0, g.U (VOX_SITE, 0, 0.3f));
    g.mod (SrcLfo1, DstCutoff, g.U (VOX_SITE, 0.05f, 0.2f));
    vibratoOnWheel (g, 1);
    g.mod (SrcVelocity, DstVolume, g.U (VOX_SITE, 0.1f, 0.3f), true);
    if (g.C (VOX_SITE, 0.6f)) { g.s (ChoOn, 1); g.s (ChoMix, g.U (VOX_SITE, 0.2f, 0.5f)); g.s (ChoRate, g.U (VOX_SITE, 0.2f, 0.9f)); }
    g.reverb (g.C (VOX_SITE, 0.7f) ? 1 : 3, g.U (VOX_SITE, 0.25f, 0.45f), g.U (VOX_SITE, 0.5f, 0.9f), g.U (VOX_SITE, 2.5f, 7));
    if (g.C (VOX_SITE, 0.5f)) g.delay (g.U (VOX_SITE, 0.08f, 0.2f), g.pickI (VOX_SITE, { 7, 9, 10 }), g.U (VOX_SITE, 0.25f, 0.5f));
}

void cinematicChoir (Gen& g)
{
    basePad (g);
    g.amp (g.U (VOX_SITE, 0.5f, 2.2f), g.U (VOX_SITE, 1, 3), g.U (VOX_SITE, 0.8f, 1), g.U (VOX_SITE, 2, 5));
    const int sets[] = { Cinematic, MixedChoir, MaleChoir, FemChoir };
    g.engine (1, true, g.U (VOX_SITE, -6, -2), 0, g.U (VOX_SITE, 1.1f, 1.6f), g.C (VOX_SITE, 0.3f) ? -1 : 0);
    g.sampler (g.pick (VOX_SITE, sets), g.pick (VOX_SITE, sets), g.U (VOX_SITE, 0, 0.6f), 0);
    g.filter (1, 1, g.U (VOX_SITE, 3000, 12000), 0.1f, g.U (VOX_SITE, 0, 0.2f));
    g.engine (2, g.C (VOX_SITE, 0.6f), g.U (VOX_SITE, -15, -8), 0, 1.2f, g.C (VOX_SITE, 0.5f) ? -1 : 0);
    g.formant (g.pickF (VOX_SITE, { 0.0f, 0.75f, 0.85f }), g.U (VOX_SITE, 0.1f, 0.5f), 0.2f, g.U (VOX_SITE, 0.1f, 0.3f), g.U (VOX_SITE, 0.5f, 1.0f));
    g.engine (0, g.C (VOX_SITE, 0.4f), g.U (VOX_SITE, -22, -14), 0, 1, -1);
    g.s (Osc1Wave, (float) g.pickI (VOX_SITE, { 0, 1, 2 })); g.s (Osc1Level, 0.6f); g.s (Osc2Level, 0); g.s (SubLevel, g.U (VOX_SITE, 0.2f, 0.6f));
    g.filter (0, g.pickI (VOX_SITE, { 0, 1, 6 }), g.U (VOX_SITE, 400, 1200), g.U (VOX_SITE, 0.05f, 0.4f));
    g.s (SmpMode, g.C (VOX_SITE, 0.25f) ? 2.f : 0.f); g.s (SmpFormant, g.U (VOX_SITE, -3, 3));
    g.s (FmSource, (float) g.Ri (VOX_SITE, 0, 2)); g.s (FmVib, g.U (VOX_SITE, 0.05f, 0.3f));
    g.s (PlayMode, g.C (VOX_SITE, 0.2f) ? 3.f : 0.f); g.s (StackVoices, (float) g.Ri (VOX_SITE, 2, 3)); g.s (StackDetune, g.U (VOX_SITE, 0.05f, 0.2f));
    g.env (1, g.U (VOX_SITE, 2, 6), 3, 0.6f, 3);
    g.mod (SrcEnv2, DstCutoff, g.U (VOX_SITE, 0.1f, 0.3f), true);
    g.mod (SrcModWheel, DstVolume, g.U (VOX_SITE, 0.2f, 0.5f), true);
    g.mod (SrcModWheel, DstFormantY, g.U (VOX_SITE, 0.2f, 0.5f), true);
    g.lfo (0, g.pickI (VOX_SITE, { 6, 0, 1 }), g.U (VOX_SITE, 0.1f, 0.3f));
    g.mod (SrcLfo1, g.pickI (VOX_SITE, { DstPan, DstFormantX, DstCutoff }), g.U (VOX_SITE, 0.05f, 0.2f));
    g.reverb (g.C (VOX_SITE, 0.6f) ? 1 : 3, g.U (VOX_SITE, 0.35f, 0.55f), g.U (VOX_SITE, 0.7f, 1.0f), g.U (VOX_SITE, 4, 10), g.U (VOX_SITE, 0.3f, 0.6f), g.U (VOX_SITE, 20, 60));
    g.s (engineParam (1, E1_FType), (float) g.pickI (VOX_SITE, { 1, 0, 7, 2 }));
    if (g.C (VOX_SITE, 0.35f)) { g.s (ChoOn, 1); g.s (ChoMix, g.U (VOX_SITE, 0.15f, 0.35f)); }
    g.s (EqOn, 1); g.s (EqLoCut, g.U (VOX_SITE, 40, 90)); g.s (EqHighG, g.U (VOX_SITE, 0, 3));
    if (g.C (VOX_SITE, 0.3f)) g.delay (0.1f, 7, 0.35f);
    if (g.C (VOX_SITE, 0.3f)) { g.s (DrfOn, 1); g.s (DrfDepth, 0.15f); }
}

void etherealVoices (Gen& g)
{
    basePad (g);
    g.amp (g.U (VOX_SITE, 0.6f, 2.5f), 2, 0.9f, g.U (VOX_SITE, 3, 7));
    const int sets[] = { Ethereal, FOo, FemChoir, FAh, Breath };
    g.engine (1, true, g.U (VOX_SITE, -7, -3), 0, 1.5f);
    g.sampler (g.pick (VOX_SITE, sets), g.pick (VOX_SITE, sets), g.U (VOX_SITE, 0, 0.8f), g.C (VOX_SITE, 0.6f) ? 1 : 0);
    g.s (GrainSize, g.U (VOX_SITE, 60, 220)); g.s (GrainDens, g.U (VOX_SITE, 2, 6)); g.s (GrainSpeed, g.U (VOX_SITE, -0.3f, 0.4f)); g.s (GrainRand, g.U (VOX_SITE, 0.1f, 0.5f));
    g.filter (1, g.C (VOX_SITE, 0.5f) ? 7 : 1, g.U (VOX_SITE, 4000, 14000), g.U (VOX_SITE, 0.1f, 0.4f));
    g.s (engineParam (1, E1_FMorph), g.U (VOX_SITE, 0.1f, 0.6f));
    g.engine (2, g.C (VOX_SITE, 0.6f), g.U (VOX_SITE, -14, -8), 0, 1.3f, g.pickI (VOX_SITE, { 1, 0, 1 }));
    g.formant (g.pickF (VOX_SITE, { 1.0f, 0.75f, 0.5f }), g.U (VOX_SITE, 0.7f, 1.0f), g.U (VOX_SITE, 0.3f, 0.6f), g.U (VOX_SITE, 0.2f, 0.6f), g.U (VOX_SITE, 0.5f, 1));
    g.engine (0, g.C (VOX_SITE, 0.35f), g.U (VOX_SITE, -20, -13), 0, 1, 1);
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 0, 1)); g.s (Osc2Level, 0); g.filter (0, 0, 3000, 0.1f);
    g.s (SmpReverse, g.C (VOX_SITE, 0.2f) ? 1.f : 0.f);
    g.lfo (0, 6, g.U (VOX_SITE, 0.05f, 0.2f));
    g.mod (SrcLfo1, DstSamplePos, g.U (VOX_SITE, 0.1f, 0.3f));
    g.lfo (2, 0, g.U (VOX_SITE, 0.03f, 0.1f), false, 7, false, 0, 0.25f);
    g.mod (SrcLfo3, DstCutoff, g.U (VOX_SITE, 0.05f, 0.15f));
    vibratoOnWheel (g, 1);
    g.s (GrnOn, 1); g.s (GrnMix, g.U (VOX_SITE, 0.2f, 0.45f)); g.s (GrnPitch, g.pickF (VOX_SITE, { 12.0f, 0.0f, 7.0f, 19.0f }));
    g.s (GrnSpray, g.U (VOX_SITE, 0.3f, 0.8f)); g.s (GrnFb, g.U (VOX_SITE, 0.1f, 0.4f));
    g.reverb (3, g.U (VOX_SITE, 0.45f, 0.65f), g.U (VOX_SITE, 0.8f, 1), g.U (VOX_SITE, 8, 20), 0.35f, 40);
    g.s (ChoOn, 1); g.s (ChoMix, g.U (VOX_SITE, 0.2f, 0.4f));
}

void analogVocals (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.002f, 0.08f), g.U (VOX_SITE, 0.3f, 1.2f), g.U (VOX_SITE, 0.5f, 0.9f), g.U (VOX_SITE, 0.2f, 0.9f));
    g.engine (0, true, g.U (VOX_SITE, -8, -4));
    g.s (Osc1Wave, (float) g.pickI (VOX_SITE, { 2, 3, 4, 5 })); g.s (Osc1PW, g.U (VOX_SITE, 0.2f, 0.5f)); g.s (Osc1Shape, g.U (VOX_SITE, 0.4f, 1));
    g.s (Osc2Wave, (float) g.Ri (VOX_SITE, 1, 3)); g.s (Osc2Semi, (float) g.pickI (VOX_SITE, { 0, 0, 12, -12, 7 })); g.s (Osc2Fine, g.U (VOX_SITE, -10, 10));
    g.s (Osc2Level, g.U (VOX_SITE, 0.3f, 0.8f)); g.s (Drift, g.U (VOX_SITE, 0.2f, 0.6f));
    g.filter (0, g.C (VOX_SITE, 0.6f) ? 8 : 6, g.U (VOX_SITE, 200, 3000), g.U (VOX_SITE, 0.3f, 0.8f), g.U (VOX_SITE, 0.1f, 0.5f), 0.2f, g.U (VOX_SITE, 0, 0.4f));
    g.engine (2, g.C (VOX_SITE, 0.7f), g.U (VOX_SITE, -12, -6));
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.1f, 0.7f), g.U (VOX_SITE, 0.05f, 0.2f), g.U (VOX_SITE, 0.1f, 0.5f));
    g.s (FmSource, (float) g.Ri (VOX_SITE, 0, 2)); g.s (FmIntensity, g.U (VOX_SITE, 0.6f, 1));
    g.engine (1, g.C (VOX_SITE, 0.3f), g.U (VOX_SITE, -16, -10));
    g.sampler (g.pickI (VOX_SITE, { MAh, MOh, FAh, Solo }));
    const int play = g.pickI (VOX_SITE, { 0, 0, 1, 2 });
    g.s (PlayMode, (float) play);
    if (play != 0) g.s (Glide, g.U (VOX_SITE, 0.04f, 0.25f));
    g.lfo (0, g.pickI (VOX_SITE, { 0, 1, 5 }), g.U (VOX_SITE, 0.3f, 4), g.C (VOX_SITE, 0.4f), g.pickI (VOX_SITE, { 7, 10, 13 }), true);
    g.mod (SrcLfo1, DstFormantX, g.U (VOX_SITE, 0.2f, 0.5f));
    g.mod (SrcLfo1, DstCutoff, g.U (VOX_SITE, 0.05f, 0.25f));
    g.mod (SrcModWheel, DstFormantX, g.U (VOX_SITE, 0.3f, 0.7f), true);
    g.mod (SrcAftertouch, DstCutoff, g.U (VOX_SITE, 0.1f, 0.3f), true);
    g.mod (SrcEnv1, DstFormantY, g.U (VOX_SITE, -0.3f, 0.3f), true);
    g.s (SatOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (SatDrive, g.U (VOX_SITE, 0.1f, 0.5f));
    g.s (ChoOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f);
    g.reverb (g.Ri (VOX_SITE, 0, 2), g.U (VOX_SITE, 0.1f, 0.3f), g.U (VOX_SITE, 0.3f, 0.7f), g.U (VOX_SITE, 1, 3));
    if (g.C (VOX_SITE, 0.5f)) g.delay (g.U (VOX_SITE, 0.1f, 0.25f), g.pickI (VOX_SITE, { 9, 10, 11 }), g.U (VOX_SITE, 0.2f, 0.5f));
}

void vintageVocalSynths (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.01f, 0.2f), g.U (VOX_SITE, 0.4f, 1.5f), g.U (VOX_SITE, 0.6f, 0.95f), g.U (VOX_SITE, 0.4f, 1.5f));
    const int sets[] = { FAh, MixedChoir, FOh, MAh, FemChoir, MaleChoir };
    g.engine (1, true, g.U (VOX_SITE, -6, -3), 0, 1.0f);
    g.sampler (g.pick (VOX_SITE, sets), g.pick (VOX_SITE, sets), g.C (VOX_SITE, 0.4f) ? 0.5f : 0.0f, 0);
    g.s (SmpLoopS, g.U (VOX_SITE, 0.2f, 0.4f)); g.s (SmpLoopE, g.U (VOX_SITE, 0.6f, 0.9f)); g.s (SmpXfade, g.U (VOX_SITE, 0.05f, 0.3f));
    g.filter (1, g.C (VOX_SITE, 0.5f) ? 0 : 1, g.U (VOX_SITE, 2000, 7000), g.U (VOX_SITE, 0.1f, 0.35f), g.U (VOX_SITE, 0.1f, 0.3f));
    g.engine (0, g.C (VOX_SITE, 0.6f), g.U (VOX_SITE, -14, -8), 0, 1, g.pickI (VOX_SITE, { 0, 0, -1, 1 }));
    g.s (Osc1Wave, (float) g.pickI (VOX_SITE, { 4, 4, 2, 3 })); g.s (Osc1PW, g.U (VOX_SITE, 0.3f, 0.5f)); g.s (Osc2Level, g.C (VOX_SITE, 0.4f) ? g.U (VOX_SITE, 0.2f, 0.5f) : 0.0f);
    g.s (Osc2Semi, (float) g.pickI (VOX_SITE, { 12, -12, 7, 0 })); g.s (Osc1Level, 0.7f);
    g.filter (0, g.pickI (VOX_SITE, { 0, 1, 6 }), g.U (VOX_SITE, 1500, 4000), g.U (VOX_SITE, 0.1f, 0.5f), g.U (VOX_SITE, 0.1f, 0.4f));
    g.s (PlayMode, (float) g.pickI (VOX_SITE, { 0, 0, 0, 1 })); g.s (Glide, g.C (VOX_SITE, 0.3f) ? g.U (VOX_SITE, 0.02f, 0.12f) : 0.0f);
    g.engine (2, g.C (VOX_SITE, 0.3f), -14); g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.3f, 0.8f), 0.1f, 0.1f);
    g.lfo (0, 1, g.U (VOX_SITE, 0.3f, 1.2f));
    g.mod (SrcLfo1, DstPulseWidth, g.U (VOX_SITE, 0.3f, 0.6f));
    g.lfo (1, 0, g.U (VOX_SITE, 4.5f, 6), false, 7, true, 0.5f);
    g.mod (SrcLfo2, DstPitch, g.U (VOX_SITE, 0.003f, 0.008f));
    g.mod (SrcModWheel, DstCutoff, g.U (VOX_SITE, 0.2f, 0.4f), true);
    g.s (CrsOn, 1); g.s (CrsBits, g.U (VOX_SITE, 10, 14)); g.s (CrsRate, g.U (VOX_SITE, 1.5f, 3)); g.s (CrsMix, g.U (VOX_SITE, 0.3f, 0.7f));
    g.s (ChoOn, 1); g.s (ChoMix, g.U (VOX_SITE, 0.35f, 0.6f)); g.s (ChoRate, g.U (VOX_SITE, 0.4f, 1.2f)); g.s (ChoVoices, 2);
    g.s (TdlOn, g.C (VOX_SITE, 0.6f) ? 1.f : 0.f); g.s (TdlMix, g.U (VOX_SITE, 0.1f, 0.25f)); g.s (TdlWow, g.U (VOX_SITE, 0.2f, 0.6f));
    if (g.C (VOX_SITE, 0.35f)) { g.s (FlaOn, 1); g.s (FlaMix, g.U (VOX_SITE, 0.2f, 0.4f)); }
    g.s (SatOn, g.C (VOX_SITE, 0.7f) ? 1.f : 0.f); g.s (SatDrive, g.U (VOX_SITE, 0.1f, 0.35f)); g.s (SatTone, g.U (VOX_SITE, 0.3f, 0.6f));
    g.reverb (g.pickI (VOX_SITE, { 0, 2 }), g.U (VOX_SITE, 0.15f, 0.3f), g.U (VOX_SITE, 0.4f, 0.7f), g.U (VOX_SITE, 1.5f, 3.5f));
    g.s (EqOn, 1); g.s (EqHiCut, g.U (VOX_SITE, 9000, 15000)); g.s (EqLowG, g.U (VOX_SITE, 0, 3));
}

void vocalTextures (Gen& g)
{
    basePad (g);
    const int sets[] = { Texture, Breath, Whisper, Experimental, Ethereal };
    g.engine (1, true, g.U (VOX_SITE, -6, -2), 0, 1.4f);
    g.sampler (g.pick (VOX_SITE, sets), g.pick (VOX_SITE, sets), g.U (VOX_SITE, 0.2f, 0.8f), g.C (VOX_SITE, 0.75f) ? 1 : 0);
    g.s (GrainSize, g.U (VOX_SITE, 20, 150)); g.s (GrainDens, g.U (VOX_SITE, 3, 8)); g.s (GrainSpeed, g.U (VOX_SITE, -0.5f, 0.6f));
    g.s (GrainTex, g.U (VOX_SITE, 0.1f, 0.9f)); g.s (GrainRand, g.U (VOX_SITE, 0.2f, 0.7f));
    g.filter (1, g.pickI (VOX_SITE, { 4, 7, 1, 8 }), g.U (VOX_SITE, 600, 6000), g.U (VOX_SITE, 0.2f, 0.6f));
    g.engine (2, g.C (VOX_SITE, 0.5f), g.U (VOX_SITE, -14, -8));
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.2f, 0.9f), g.U (VOX_SITE, 0.5f, 1.0f), g.U (VOX_SITE, 0.4f, 1.0f));
    g.s (FmNoise, g.U (VOX_SITE, 0.2f, 0.6f));
    g.lfo (0, 6, g.U (VOX_SITE, 0.08f, 0.5f));
    g.lfo (1, 5, g.U (VOX_SITE, 0.5f, 3));
    g.mod (SrcLfo1, DstSamplePos, g.U (VOX_SITE, 0.2f, 0.5f));
    g.mod (SrcLfo2, DstGrainDensity, g.U (VOX_SITE, 0.1f, 0.4f));
    g.mod (SrcLfo1, DstFormantX, g.U (VOX_SITE, 0.3f, 0.6f));
    g.mod (SrcModWheel, DstGrainSize, g.U (VOX_SITE, -0.6f, 0.6f), true);
    g.s (PhaOn, g.C (VOX_SITE, 0.4f) ? 1.f : 0.f);
    g.reverb (3, g.U (VOX_SITE, 0.3f, 0.55f), 0.8f, g.U (VOX_SITE, 3, 10));
    if (g.C (VOX_SITE, 0.4f)) { g.s (GrnOn, 1); g.s (GrnMix, g.U (VOX_SITE, 0.2f, 0.4f)); g.s (GrnSpray, 0.7f); }
}

void atmospheric (Gen& g)
{
    basePad (g);
    g.amp (g.U (VOX_SITE, 1.0f, 3.5f), 3, 0.9f, g.U (VOX_SITE, 3, 8));
    g.engine (1, true, g.U (VOX_SITE, -8, -4), 0, 1.6f);
    g.sampler (g.pickI (VOX_SITE, { Ethereal, FemChoir, FOo, Texture, Breath }), g.pickI (VOX_SITE, { Breath, Whisper, FOo }), g.U (VOX_SITE, 0.1f, 0.5f), g.Ri (VOX_SITE, 0, 1));
    g.filter (1, g.pickI (VOX_SITE, { 1, 7, 4, 0 }), g.U (VOX_SITE, 1500, 6000), g.U (VOX_SITE, 0.1f, 0.4f));
    g.s (engineParam (1, E1_FMorph), g.U (VOX_SITE, 0, 1));
    g.engine (0, g.C (VOX_SITE, 0.75f), g.U (VOX_SITE, -18, -10), 0, 1, g.pickI (VOX_SITE, { -1, 0, 0, 1 }));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 0, 5)); g.s (Osc1Level, g.U (VOX_SITE, 0, 0.4f)); g.s (Osc2Level, g.U (VOX_SITE, 0, 0.3f)); g.s (Osc2Semi, (float) g.pickI (VOX_SITE, { 7, 12, 0, 19 }));
    g.s (NoiseLevel, g.U (VOX_SITE, 0.2f, 0.8f)); g.s (NoiseType, (float) g.Ri (VOX_SITE, 0, 1));
    g.filter (0, g.pickI (VOX_SITE, { 4, 8, 9, 7 }), g.U (VOX_SITE, 500, 3000), g.U (VOX_SITE, 0.4f, 0.8f), 0, 0);
    g.lfo (0, g.pickI (VOX_SITE, { 0, 1, 6 }), g.U (VOX_SITE, 0.03f, 0.15f), false, 7, false, 0, g.U (VOX_SITE, 0, 0.4f));
    if (g.C (VOX_SITE, 0.5f)) { g.s (ChoOn, 1); g.s (ChoMix, g.U (VOX_SITE, 0.2f, 0.5f)); } else { g.s (PhaOn, 1); g.s (PhaRate, g.U (VOX_SITE, 0.03f, 0.2f)); g.s (PhaMix, g.U (VOX_SITE, 0.2f, 0.5f)); }
    if (g.C (VOX_SITE, 0.4f)) { g.s (GrnOn, 1); g.s (GrnMix, g.U (VOX_SITE, 0.15f, 0.35f)); g.s (GrnPitch, g.pickF (VOX_SITE, { 0.0f, 12.0f, -12.0f })); }
    g.mod (SrcLfo1, DstCutoff, g.U (VOX_SITE, 0.2f, 0.4f));
    g.lfo (1, 6, g.U (VOX_SITE, 0.05f, 0.2f));
    g.mod (SrcLfo2, DstPan, g.U (VOX_SITE, 0.2f, 0.4f));
    g.mod (SrcModWheel, DstFormantY, g.U (VOX_SITE, 0.2f, 0.5f), true);
    g.engine (2, g.C (VOX_SITE, 0.4f), -14);
    g.formant (g.U (VOX_SITE, 0.5f, 1), 0.8f, 0.6f, 0.5f, 1);
    g.s (TdlOn, 1); g.s (TdlMix, g.U (VOX_SITE, 0.15f, 0.3f)); g.s (TdlFb, g.U (VOX_SITE, 0.4f, 0.7f)); g.s (TdlTime, g.U (VOX_SITE, 300, 900));
    g.reverb (3, g.U (VOX_SITE, 0.45f, 0.65f), 1.0f, g.U (VOX_SITE, 10, 25), 0.5f, 60);
}

void darkCinematic (Gen& g)
{
    basePad (g);
    g.amp (g.U (VOX_SITE, 0.2f, 2), 2, 0.85f, g.U (VOX_SITE, 2, 6));
    g.engine (1, true, g.U (VOX_SITE, -5, -2), 0, 1.3f, g.pickI (VOX_SITE, { -1, -1, 0 }));
    g.sampler (g.pickI (VOX_SITE, { MaleChoir, MOo, MOh, MUh, Cinematic }), g.pickI (VOX_SITE, { MaleChoir, Experimental, Breath }), g.U (VOX_SITE, 0, 0.4f));
    g.filter (1, g.pickI (VOX_SITE, { 0, 1, 6 }), g.U (VOX_SITE, 500, 1800), g.U (VOX_SITE, 0.2f, 0.5f), g.U (VOX_SITE, 0, 0.3f), 0.2f, g.U (VOX_SITE, 0, 0.3f));
    g.engine (0, true, g.U (VOX_SITE, -14, -8), 0, 1, -1);
    g.s (Osc1Wave, (float) g.pickI (VOX_SITE, { 2, 3 })); g.s (SubLevel, g.U (VOX_SITE, 0.4f, 0.8f)); g.s (SubOct, 1);
    g.s (Drift, g.U (VOX_SITE, 0.3f, 0.7f));
    g.filter (0, 1, g.U (VOX_SITE, 200, 700), g.U (VOX_SITE, 0.2f, 0.5f));
    g.engine (2, g.C (VOX_SITE, 0.5f), -12, 0, 1, -1);
    g.formant (g.U (VOX_SITE, 0.7f, 1), g.U (VOX_SITE, 0, 0.2f), 0.3f, 0.3f, 0.7f);
    g.env (2, g.U (VOX_SITE, 3, 8), 4, 0.2f, 4);
    g.mod (SrcEnv3, DstCutoff, g.U (VOX_SITE, 0.2f, 0.5f), true);
    g.lfo (0, 6, g.U (VOX_SITE, 0.05f, 0.2f));
    g.mod (SrcLfo1, DstPitch, g.U (VOX_SITE, 0.002f, 0.006f));
    g.mod (SrcModWheel, DstDistDrive, g.U (VOX_SITE, 0.2f, 0.5f), true);
    g.s (DstOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (DstDrive, g.U (VOX_SITE, 0.1f, 0.3f)); g.s (DstType, (float) g.Ri (VOX_SITE, 0, 4)); g.s (DstMix, g.U (VOX_SITE, 0.2f, 0.5f));
    g.s (DrfOn, 1); g.s (DrfDepth, g.U (VOX_SITE, 0.2f, 0.5f));
    g.reverb (g.pickI (VOX_SITE, { 1, 3 }), g.U (VOX_SITE, 0.35f, 0.55f), 1.0f, g.U (VOX_SITE, 6, 18), g.U (VOX_SITE, 0.5f, 0.8f), 30);
    g.s (EqOn, 1); g.s (EqLowG, g.U (VOX_SITE, 2, 5)); g.s (EqHighG, g.U (VOX_SITE, -6, -2));
}

void experimental (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.005f, 1), g.U (VOX_SITE, 0.2f, 2), g.U (VOX_SITE, 0.3f, 1), g.U (VOX_SITE, 0.3f, 3));
    g.engine (0, g.C (VOX_SITE, 0.7f), g.U (VOX_SITE, -10, -5));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 0, 5)); g.s (Osc2Wave, (float) g.Ri (VOX_SITE, 0, 3)); g.s (Osc2Semi, (float) g.Ri (VOX_SITE, -12, 19));
    g.s (RingMod, g.U (VOX_SITE, 0, 0.8f)); g.s (CrossMod, g.U (VOX_SITE, 0, 0.7f)); g.s (PhaseMod, g.U (VOX_SITE, 0, 0.8f)); g.s (Osc2FM, g.U (VOX_SITE, 0, 0.5f));
    g.s (Osc3Level, g.U (VOX_SITE, 0, 0.5f)); g.s (Osc1Sync, g.C (VOX_SITE, 0.3f) ? 1.f : 0.f);
    g.filter (0, g.Ri (VOX_SITE, 0, 9), g.U (VOX_SITE, 200, 8000), g.U (VOX_SITE, 0.2f, 0.9f), g.U (VOX_SITE, -0.5f, 0.5f));
    g.engine (1, true, g.U (VOX_SITE, -8, -3));
    g.sampler (Experimental, g.Ri (VOX_SITE, 0, 19), g.U (VOX_SITE, 0, 1), g.Ri (VOX_SITE, 0, 2));
    g.s (SmpReverse, g.C (VOX_SITE, 0.3f) ? 1.f : 0.f); g.s (SmpFormant, g.U (VOX_SITE, -10, 10));
    g.engine (2, g.C (VOX_SITE, 0.5f), -10);
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.5f, 1), g.U (VOX_SITE, 0, 1));
    g.s (FmShift, g.U (VOX_SITE, -12, 12)); g.s (FmMoveRate, g.U (VOX_SITE, 1, 8));
    g.lfo (0, 5, g.U (VOX_SITE, 2, 12), g.C (VOX_SITE, 0.5f), g.Ri (VOX_SITE, 10, 15), true);
    g.lfo (1, 7, g.U (VOX_SITE, 0.5f, 6), g.C (VOX_SITE, 0.5f), g.Ri (VOX_SITE, 7, 13));
    g.customSteps();
    g.mod (SrcLfo1, g.pickI (VOX_SITE, { DstCutoff, DstFormantX, DstSamplePos, DstPitch }), g.U (VOX_SITE, 0.1f, 0.4f));
    g.mod (SrcLfo2, g.pickI (VOX_SITE, { DstOsc2Pitch, DstFormantFreq, DstPan, DstResonance }), g.U (VOX_SITE, 0.1f, 0.5f));
    g.mod (SrcRandom, DstFormantY, g.U (VOX_SITE, 0.2f, 0.6f));
    g.mod (SrcEnvFollow, DstCutoff, g.U (VOX_SITE, -0.4f, 0.4f), true);
    g.s (GliOn, 1); g.s (GliChance, g.U (VOX_SITE, 0.2f, 0.6f)); g.s (GliDiv, (float) g.Ri (VOX_SITE, 12, 15));
    g.s (CrsOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (CrsBits, g.U (VOX_SITE, 4, 10)); g.s (CrsRate, g.U (VOX_SITE, 2, 12));
    g.s (FlaOn, g.C (VOX_SITE, 0.4f) ? 1.f : 0.f);
    g.reverb (g.Ri (VOX_SITE, 0, 3), g.U (VOX_SITE, 0.15f, 0.4f), g.U (VOX_SITE, 0.3f, 1), g.U (VOX_SITE, 1, 8));
    if (g.C (VOX_SITE, 0.5f)) g.delay (g.U (VOX_SITE, 0.15f, 0.3f), g.Ri (VOX_SITE, 9, 14), g.U (VOX_SITE, 0.3f, 0.7f));
}

void rhythmicVocals (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.002f, 0.02f), g.U (VOX_SITE, 0.15f, 0.6f), g.U (VOX_SITE, 0.4f, 0.9f), g.U (VOX_SITE, 0.1f, 0.5f));
    g.engine (1, true, g.U (VOX_SITE, -5, -2));
    g.sampler (g.Ri (VOX_SITE, 0, 13), g.Ri (VOX_SITE, 0, 19), g.C (VOX_SITE, 0.3f) ? 0.4f : 0.0f, g.C (VOX_SITE, 0.3f) ? 1 : 0);
    g.filter (1, g.Ri (VOX_SITE, 0, 1), g.U (VOX_SITE, 2500, 12000), g.U (VOX_SITE, 0.1f, 0.4f), g.U (VOX_SITE, 0.1f, 0.4f));
    g.engine (0, g.C (VOX_SITE, 0.6f), g.U (VOX_SITE, -12, -6));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 2, 4)); g.filter (0, 1, g.U (VOX_SITE, 600, 3000), g.U (VOX_SITE, 0.2f, 0.5f), g.U (VOX_SITE, 0.3f, 0.6f));
    g.env (0, 0.002f, g.U (VOX_SITE, 0.1f, 0.35f), 0.0f, 0.2f);
    g.s (StuOn, 1); g.s (StuPattern, (float) g.Ri (VOX_SITE, 0, 7)); g.s (StuDiv, (float) g.pickI (VOX_SITE, { 10, 13, 15, 11 }));
    g.s (StuRepeats, (float) g.Ri (VOX_SITE, 2, 8)); g.s (StuRetrig, (float) g.pickI (VOX_SITE, { 3, 4, 2 })); g.s (StuGate, g.U (VOX_SITE, 0.5f, 1));
    g.s (StuRandom, g.U (VOX_SITE, 0, 0.4f)); g.s (StuPitch, g.C (VOX_SITE, 0.3f) ? g.pickF (VOX_SITE, { -1.0f, 1.0f, 2.0f, -2.0f }) : 0.0f);
    g.s (StuReverse, g.C (VOX_SITE, 0.25f) ? 1.f : 0.f);
    const bool useArp = g.C (VOX_SITE, 0.5f);
    g.s (ArpOn, useArp ? 1.f : 0.f); g.s (ArpMode, (float) g.Ri (VOX_SITE, 0, 6)); g.s (ArpDiv, (float) g.pickI (VOX_SITE, { 10, 13, 11 }));
    g.s (ArpGate, g.U (VOX_SITE, 0.3f, 0.9f)); g.s (ArpOct, (float) g.Ri (VOX_SITE, 1, 3)); g.s (ArpSwing, g.U (VOX_SITE, 0, 0.35f));
    g.seqRandom (0.8f, true);
    g.s (SeqDiv, (float) g.pickI (VOX_SITE, { 13, 10, 15 }));
    g.mod (SrcStepSeq, g.pickI (VOX_SITE, { DstCutoff, DstFormantX, DstVolume }), g.U (VOX_SITE, 0.2f, 0.5f));
    g.mod (SrcModWheel, DstStutterMix, g.U (VOX_SITE, -0.8f, -0.4f), true);
    g.delay (g.U (VOX_SITE, 0.12f, 0.3f), g.pickI (VOX_SITE, { 9, 10, 12 }), g.U (VOX_SITE, 0.3f, 0.6f));
    g.reverb (g.Ri (VOX_SITE, 0, 2), g.U (VOX_SITE, 0.1f, 0.25f), g.U (VOX_SITE, 0.3f, 0.6f), g.U (VOX_SITE, 1, 3));
    g.s (CmpOn, 1); g.s (CmpThresh, g.U (VOX_SITE, -20, -10));
}

void hybridSynths (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.005f, 0.5f), g.U (VOX_SITE, 0.4f, 2), g.U (VOX_SITE, 0.5f, 0.9f), g.U (VOX_SITE, 0.5f, 2.5f));
    g.engine (0, true, g.U (VOX_SITE, -9, -5), 0, 1);
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 2, 5)); g.s (Osc2Wave, (float) g.Ri (VOX_SITE, 1, 3)); g.s (UniVoices, (float) g.Ri (VOX_SITE, 3, 8));
    g.s (UniDetune, g.U (VOX_SITE, 0.15f, 0.5f)); g.s (UniSpread, g.U (VOX_SITE, 0.5f, 1)); g.s (Osc2Semi, (float) g.pickI (VOX_SITE, { 0, 12, 7, -12 }));
    g.filter (0, g.pickI (VOX_SITE, { 1, 6, 2, 7 }), g.U (VOX_SITE, 800, 6000), g.U (VOX_SITE, 0.1f, 0.5f), g.U (VOX_SITE, 0.2f, 0.6f));
    g.engine (1, true, g.U (VOX_SITE, -9, -5), 0, 1.2f);
    g.sampler (g.Ri (VOX_SITE, 0, 18), g.Ri (VOX_SITE, 0, 18), g.U (VOX_SITE, 0, 0.7f), g.Ri (VOX_SITE, 0, 2));
    g.filter (1, 1, g.U (VOX_SITE, 2000, 10000), 0.2f);
    g.engine (2, true, g.U (VOX_SITE, -12, -7));
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.2f, 0.9f), g.U (VOX_SITE, 0.1f, 0.3f), g.U (VOX_SITE, 0.1f, 0.5f), g.U (VOX_SITE, 0, 0.8f));
    if (g.C (VOX_SITE, 0.5f)) { g.ampE (0, 0.003f, g.U (VOX_SITE, 0.2f, 0.8f), g.U (VOX_SITE, 0.2f, 0.5f), 0.6f); g.ampE (1, g.U (VOX_SITE, 0.3f, 1.2f), 1, 0.9f, 2); g.ampE (2, g.U (VOX_SITE, 0.05f, 0.5f), 1, 0.8f, 1.5f); }
    g.lfo (0, g.Ri (VOX_SITE, 0, 4), g.U (VOX_SITE, 0.1f, 2));
    g.mod (SrcLfo1, DstOscMix, g.U (VOX_SITE, 0.2f, 0.6f));
    g.mod (SrcLfo1, DstFormantX, g.U (VOX_SITE, 0.1f, 0.4f));
    g.mod (SrcEnv1, DstCutoff, g.U (VOX_SITE, 0.1f, 0.3f), true);
    g.mod (SrcModWheel, DstE3Vol, g.U (VOX_SITE, 0.3f, 0.8f), true);
    g.mod (SrcVelocity, DstCutoff, g.U (VOX_SITE, 0.1f, 0.3f), true);
    g.s (ChoOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f);
    g.reverb (g.Ri (VOX_SITE, 0, 3), g.U (VOX_SITE, 0.15f, 0.35f), g.U (VOX_SITE, 0.4f, 0.8f), g.U (VOX_SITE, 2, 5));
    if (g.C (VOX_SITE, 0.6f)) g.delay (g.U (VOX_SITE, 0.1f, 0.25f), g.Ri (VOX_SITE, 9, 13), g.U (VOX_SITE, 0.2f, 0.5f));
    g.s (PlayMode, (float) g.pickI (VOX_SITE, { 0, 0, 3 }));
    g.s (StackVoices, (float) g.Ri (VOX_SITE, 2, 5)); g.s (StackDetune, g.U (VOX_SITE, 0.1f, 0.3f));
}

void ambient (Gen& g)
{
    basePad (g);
    g.amp (g.U (VOX_SITE, 1.5f, 5), 4, 1, g.U (VOX_SITE, 4, 12));
    g.engine (1, true, g.U (VOX_SITE, -7, -4), 0, 1.5f);
    g.sampler (g.pickI (VOX_SITE, { FOo, FOh, Ethereal, FemChoir, Breath }), g.Ri (VOX_SITE, 0, 18), g.U (VOX_SITE, 0, 0.5f), g.Ri (VOX_SITE, 0, 1));
    g.s (GrainSize, g.U (VOX_SITE, 120, 400)); g.s (GrainSpeed, g.U (VOX_SITE, -0.1f, 0.15f));
    g.filter (1, 1, g.U (VOX_SITE, 1200, 5000), 0.1f);
    g.engine (0, g.C (VOX_SITE, 0.5f), g.U (VOX_SITE, -18, -12));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 0, 1)); g.s (Osc2Wave, 0); g.s (Osc2Semi, 12);
    g.filter (0, 0, 2500, 0.1f);
    g.engine (2, g.C (VOX_SITE, 0.5f), -15, 0, 1, g.pickI (VOX_SITE, { 0, 1, -1 }));
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.4f, 1.0f), g.U (VOX_SITE, 0.3f, 0.7f), g.U (VOX_SITE, 0.1f, 0.5f), g.U (VOX_SITE, 0.4f, 1));
    g.s (FmSource, (float) g.Ri (VOX_SITE, 0, 2));
    g.lfo (0, g.pickI (VOX_SITE, { 0, 1, 6 }), g.U (VOX_SITE, 0.02f, 0.08f), false, 7, false, 0, g.U (VOX_SITE, 0.1f, 0.5f));
    if (g.C (VOX_SITE, 0.4f)) { g.s (ChoOn, 1); g.s (ChoMix, g.U (VOX_SITE, 0.2f, 0.4f)); }
    if (g.C (VOX_SITE, 0.3f)) { g.s (DrfOn, 1); g.s (DrfDepth, g.U (VOX_SITE, 0.1f, 0.3f)); g.s (DrfNoise, g.U (VOX_SITE, 0, 0.3f)); }
    g.mod (SrcLfo1, DstCutoff, g.U (VOX_SITE, 0.1f, 0.25f));
    g.mod (SrcLfo1, DstPan, g.U (VOX_SITE, 0.1f, 0.3f));
    g.mod (SrcModWheel, DstReverbMix, g.U (VOX_SITE, 0.2f, 0.4f), true);
    g.s (GrnOn, 1); g.s (GrnMix, g.U (VOX_SITE, 0.25f, 0.5f)); g.s (GrnSize, g.U (VOX_SITE, 150, 380)); g.s (GrnDens, g.U (VOX_SITE, 4, 14));
    g.reverb (3, g.U (VOX_SITE, 0.5f, 0.7f), 1.0f, g.U (VOX_SITE, 12, 30), 0.55f, 80);
    g.s (TdlOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (TdlMix, 0.18f);
    g.s (EqOn, 1); g.s (EqHiCut, g.U (VOX_SITE, 7000, 12000));
}

void electronic (Gen& g)
{
    g.amp (0.001f, g.U (VOX_SITE, 0.12f, 0.6f), g.U (VOX_SITE, 0.0f, 0.4f), g.U (VOX_SITE, 0.1f, 0.5f));
    g.s (Polyphony, 12);
    g.engine (0, true, g.U (VOX_SITE, -7, -4));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 2, 4)); g.s (Osc2Wave, (float) g.Ri (VOX_SITE, 2, 3)); g.s (Osc2Semi, (float) g.pickI (VOX_SITE, { 0, 7, 12, -12, 5 }));
    g.s (UniVoices, (float) g.Ri (VOX_SITE, 1, 6)); g.s (UniDetune, g.U (VOX_SITE, 0.1f, 0.35f));
    g.filter (0, g.pickI (VOX_SITE, { 1, 6, 0, 2 }), g.U (VOX_SITE, 300, 2000), g.U (VOX_SITE, 0.2f, 0.7f), g.U (VOX_SITE, 0.4f, 0.9f), 0.4f, g.U (VOX_SITE, 0, 0.5f), g.U (VOX_SITE, 0.1f, 0.4f));
    g.env (0, 0.001f, g.U (VOX_SITE, 0.08f, 0.4f), 0.0f, 0.2f);
    g.engine (1, g.C (VOX_SITE, 0.6f), g.U (VOX_SITE, -10, -5));
    g.sampler (g.Ri (VOX_SITE, 0, 13), -1, 0, 0);
    g.s (SmpLoop, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (SmpStart, g.U (VOX_SITE, 0, 0.15f));
    g.filter (1, 1, g.U (VOX_SITE, 1500, 8000), 0.3f, g.U (VOX_SITE, 0.3f, 0.7f));
    g.engine (2, g.C (VOX_SITE, 0.35f), -10);
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.3f, 0.8f), 0.1f, 0.0f);
    g.mod (SrcVelocity, DstCutoff, g.U (VOX_SITE, 0.1f, 0.3f), true);
    g.mod (SrcModWheel, DstResonance, g.U (VOX_SITE, 0.1f, 0.4f), true);
    g.lfo (0, g.Ri (VOX_SITE, 0, 4), 1, true, g.pickI (VOX_SITE, { 7, 10, 13 }), false);
    g.mod (SrcLfo1, DstCutoff, g.U (VOX_SITE, 0.0f, 0.2f));
    g.delay (g.U (VOX_SITE, 0.15f, 0.3f), g.pickI (VOX_SITE, { 9, 10, 12, 11 }), g.U (VOX_SITE, 0.3f, 0.55f));
    g.reverb (g.Ri (VOX_SITE, 0, 2), g.U (VOX_SITE, 0.1f, 0.25f), 0.5f, g.U (VOX_SITE, 1, 2.5f));
    g.s (CmpOn, 1); g.s (CmpThresh, g.U (VOX_SITE, -18, -8)); g.s (CmpRatio, g.U (VOX_SITE, 2, 5));
    g.s (SatOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (SatDrive, g.U (VOX_SITE, 0.1f, 0.4f));
    if (g.C (VOX_SITE, 0.35f)) { g.s (ArpOn, 1); g.s (ArpMode, (float) g.Ri (VOX_SITE, 0, 3)); g.s (ArpOct, (float) g.Ri (VOX_SITE, 1, 3)); g.s (ArpDiv, 13); }
}

void soundDesign (Gen& g)
{
    g.amp (g.U (VOX_SITE, 0.01f, 2), g.U (VOX_SITE, 1, 5), g.U (VOX_SITE, 0.4f, 1), g.U (VOX_SITE, 1, 6));
    g.engine (0, true, g.U (VOX_SITE, -10, -5));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 0, 5)); g.s (NoiseLevel, g.U (VOX_SITE, 0.1f, 0.6f)); g.s (NoiseType, (float) g.Ri (VOX_SITE, 0, 1));
    g.s (Osc1Sync, g.C (VOX_SITE, 0.4f) ? 1.f : 0.f); g.s (RingMod, g.U (VOX_SITE, 0, 0.5f));
    g.filter (0, g.Ri (VOX_SITE, 0, 7), g.U (VOX_SITE, 200, 4000), g.U (VOX_SITE, 0.3f, 0.85f), g.U (VOX_SITE, -0.6f, 0.8f));
    g.engine (1, g.C (VOX_SITE, 0.7f), g.U (VOX_SITE, -9, -4));
    g.sampler (g.Ri (VOX_SITE, 10, 19), g.Ri (VOX_SITE, 0, 19), g.U (VOX_SITE, 0, 1), g.Ri (VOX_SITE, 0, 2));
    g.engine (2, g.C (VOX_SITE, 0.5f), -10);
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.2f, 0.8f), g.U (VOX_SITE, 0.2f, 1), g.U (VOX_SITE, 0, 1));
    const float riseTime = g.U (VOX_SITE, 2, 8);
    g.env (2, riseTime, 1, 1, g.U (VOX_SITE, 1, 4));
    const bool rising = g.C (VOX_SITE, 0.6f);
    g.mod (SrcEnv3, DstCutoff, rising ? g.U (VOX_SITE, 0.3f, 0.7f) : -g.U (VOX_SITE, 0.3f, 0.6f), true);
    g.mod (SrcEnv3, DstPitch, rising ? g.U (VOX_SITE, 0.05f, 0.5f) : -g.U (VOX_SITE, 0.05f, 0.5f), true, 1);
    g.mod (SrcEnv3, DstFormantX, g.U (VOX_SITE, 0.3f, 0.9f), true);
    g.mod (SrcEnv3, DstReverbMix, g.U (VOX_SITE, 0.1f, 0.4f), true);
    g.lfo (0, g.Ri (VOX_SITE, 0, 5), g.U (VOX_SITE, 0.5f, 9), false, 7, true, riseTime * 0.5f);
    g.mod (SrcLfo1, DstPan, g.U (VOX_SITE, 0.2f, 0.6f));
    g.mod (SrcLfo1, DstPitch, g.U (VOX_SITE, 0.0f, 0.05f));
    g.s (Glide, g.U (VOX_SITE, 0, 1.5f));
    g.s (FlaOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f); g.s (FlaFb, g.U (VOX_SITE, 0.3f, 0.9f));
    g.s (PhaOn, g.C (VOX_SITE, 0.4f) ? 1.f : 0.f);
    g.reverb (g.Ri (VOX_SITE, 1, 3), g.U (VOX_SITE, 0.3f, 0.6f), 1.0f, g.U (VOX_SITE, 4, 15));
    g.delay (g.U (VOX_SITE, 0.1f, 0.3f), g.Ri (VOX_SITE, 7, 12), g.U (VOX_SITE, 0.3f, 0.7f));
    g.s (DstOn, g.C (VOX_SITE, 0.4f) ? 1.f : 0.f); g.s (DstDrive, g.U (VOX_SITE, 0.2f, 0.6f)); g.s (DstMix, 0.5f);
}

void motionTextures (Gen& g)
{
    basePad (g);
    g.amp (g.U (VOX_SITE, 0.1f, 1.5f), 2, 0.9f, g.U (VOX_SITE, 1.5f, 4));
    g.engine (1, true, g.U (VOX_SITE, -7, -3), 0, 1.3f);
    g.sampler (g.Ri (VOX_SITE, 0, 18), g.Ri (VOX_SITE, 0, 18), g.U (VOX_SITE, 0, 0.8f), g.Ri (VOX_SITE, 0, 2));
    g.filter (1, g.pickI (VOX_SITE, { 1, 7, 8, 4 }), g.U (VOX_SITE, 1200, 6000), g.U (VOX_SITE, 0.2f, 0.6f));
    g.s (engineParam (1, E1_FMorph), g.U (VOX_SITE, 0, 1));
    g.engine (2, g.C (VOX_SITE, 0.7f), g.U (VOX_SITE, -12, -7));
    g.formant (g.U (VOX_SITE, 0, 1), g.U (VOX_SITE, 0.2f, 0.9f), 0.2f, 0.2f, g.U (VOX_SITE, 0, 1));
    g.engine (0, g.C (VOX_SITE, 0.5f), g.U (VOX_SITE, -14, -9));
    g.s (Osc1Wave, (float) g.Ri (VOX_SITE, 1, 5)); g.filter (0, 1, 2000, 0.3f);
    g.seqRandom (g.U (VOX_SITE, 0.6f, 1.0f), g.C (VOX_SITE, 0.5f));
    g.s (SeqDiv, (float) g.pickI (VOX_SITE, { 10, 13, 7, 11 })); g.s (SeqSmooth, g.U (VOX_SITE, 0.1f, 0.7f)); g.s (SeqLen, (float) g.pickI (VOX_SITE, { 16, 12, 8, 16, 7 }));
    g.s (SeqSwing, g.U (VOX_SITE, 0, 0.3f));
    g.mod (SrcStepSeq, g.pickI (VOX_SITE, { DstFormantX, DstCutoff, DstSamplePos }), g.U (VOX_SITE, 0.2f, 0.6f));
    g.mod (SrcStepSeq, g.pickI (VOX_SITE, { DstPan, DstFormantY, DstResonance }), g.U (VOX_SITE, 0.1f, 0.3f));
    g.lfo (0, g.Ri (VOX_SITE, 0, 4), 1, true, g.pickI (VOX_SITE, { 3, 4, 7, 2 }), false, 0, 0.25f);
    g.mod (SrcLfo1, DstCutoff, g.U (VOX_SITE, 0.1f, 0.3f));
    g.lfo (1, 7, 1, true, g.pickI (VOX_SITE, { 10, 13, 7 }));
    g.customSteps();
    g.mod (SrcLfo2, DstFormantX, g.U (VOX_SITE, 0.1f, 0.3f));
    g.mod (SrcModWheel, DstSamplePos, g.U (VOX_SITE, 0.2f, 0.5f), true);
    if (g.C (VOX_SITE, 0.4f)) { g.s (StuOn, 1); g.s (StuMix, g.U (VOX_SITE, 0.3f, 0.7f)); g.s (StuPattern, (float) g.Ri (VOX_SITE, 0, 7)); }
    g.s (ChoOn, g.C (VOX_SITE, 0.5f) ? 1.f : 0.f);
    g.s (PhaOn, g.C (VOX_SITE, 0.4f) ? 1.f : 0.f); g.s (PhaRate, g.U (VOX_SITE, 0.05f, 0.4f));
    g.delay (g.U (VOX_SITE, 0.1f, 0.25f), g.pickI (VOX_SITE, { 9, 10, 12 }), g.U (VOX_SITE, 0.3f, 0.5f));
    g.reverb (g.Ri (VOX_SITE, 1, 3), g.U (VOX_SITE, 0.25f, 0.45f), 0.8f, g.U (VOX_SITE, 3, 8));
}
} // namespace

Preset makeFactoryPreset (int index)
{
    index = clamp (index, 0, kNumFactoryPresets - 1);
    const int cat = factoryCategoryOf (index);
    const int local = index - categoryStart (cat);
    Gen g ((uint32_t) (index + 1) * 7919u + (uint32_t) cat * 104729u);
    g.p.setDefaults();
    g.allFxOff();
    g.s (WidOn, 0);
    // neutral starting point for every engine
    for (int e = 0; e < 3; ++e) g.engine (e, false);

    switch (cat)
    {
        case 0: vocalPads (g); break;
        case 1: cinematicChoir (g); break;
        case 2: etherealVoices (g); break;
        case 3: analogVocals (g); break;
        case 4: vintageVocalSynths (g); break;
        case 5: vocalTextures (g); break;
        case 6: atmospheric (g); break;
        case 7: darkCinematic (g); break;
        case 8: experimental (g); break;
        case 9: rhythmicVocals (g); break;
        case 10: hybridSynths (g); break;
        case 11: ambient (g); break;
        case 12: electronic (g); break;
        case 13: soundDesign (g); break;
        default: motionTextures (g); break;
    }
    // musical sanity: band-pass / high-pass / morphing filters must keep the body of the sound
    for (int e = 0; e < 3; ++e)
    {
        const int t = (int) g.p.get (engineParam (e, E1_FType));
        const float cut = g.p.get (engineParam (e, E1_Cutoff));
        if (t == 4)
        {
            g.s (engineParam (e, E1_Cutoff), clamp (cut, 500.0f, 2500.0f));
            g.s (engineParam (e, E1_Reso), std::min (0.5f, g.p.get (engineParam (e, E1_Reso))));
            g.s (engineParam (e, E1_EnvAmt), clamp (g.p.get (engineParam (e, E1_EnvAmt)), -0.3f, 0.3f));
            g.s (engineParam (e, E1_VelAmt), clamp (g.p.get (engineParam (e, E1_VelAmt)), -0.15f, 0.15f));
            g.s (engineParam (e, E1_KeyTrk), std::min (0.3f, g.p.get (engineParam (e, E1_KeyTrk))));
        }
        if (t == 3) g.s (engineParam (e, E1_Cutoff), std::min (cut, 400.0f));
        if (t == 5) g.s (engineParam (e, E1_Reso), std::min (0.4f, g.p.get (engineParam (e, E1_Reso))));
        if (t == 7)
        {
            const float m = std::min (0.5f, g.p.get (engineParam (e, E1_FMorph)));
            g.s (engineParam (e, E1_FMorph), m);
            if (m > 0.3f) g.s (engineParam (e, E1_Cutoff), clamp (cut, 600.0f, 4000.0f));
        }
    }

    // every preset must make sound: guarantee at least one engine
    bool any = false;
    for (int e = 0; e < 3; ++e) any = any || g.p.get (engineParam (e, E1_On)) > 0.5f;
    if (! any) g.engine (1, true, -5);

    // gain staging: per-preset trim measured offline by Tests/tools/ComputeTrims.cpp
    static const float trims[kNumFactoryPresets] = {
#include "FactoryPresetTrims.inc"
    };
    g.s (MasterVol, clamp (-4.0f + trims[index], -40.0f, 6.0f));
    const int A = 12, N = 17;
    g.p.name = std::string (adjectives[cat][local % A]) + " " + nouns[cat][(local * 5 + local / A) % N];
    g.p.category = factoryCategories[cat];
    g.p.author = "VOXERA Factory";
    g.p.tags = "factory";
    (void) categorySize;
    return g.p;
}
} // namespace vox
