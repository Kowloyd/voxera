// VOXERA – host transport snapshot + MIDI event type (JUCE-independent)
#pragma once
#include <cstdint>

namespace vox
{
struct Transport
{
    double bpm = 120.0;
    double ppqAtBlockStart = 0.0; // quarter notes
    bool playing = false;
    bool hasPpq = false;
};

struct MidiEvent
{
    enum Type : uint8_t { NoteOn, NoteOff, PitchBend, ChannelPressure, PolyPressure, Controller, AllNotesOff };
    Type type;
    uint8_t channel; // 1..16
    uint8_t data1;   // note / cc number
    uint8_t pad = 0;
    float value;     // velocity 0..1, bend -1..1, pressure 0..1, cc 0..1
    int sampleOffset;
};
} // namespace vox
