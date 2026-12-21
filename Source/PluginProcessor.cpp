#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace vox;

// ============================================================================ housekeeping (message thread)
class VoxeraProcessor::Housekeeping : private juce::Timer
{
public:
    explicit Housekeeping (VoxeraProcessor& p) : proc (p) { startTimerHz (30); }
    ~Housekeeping() override { stopTimer(); }

private:
    void timerCallback() override
    {
        proc.midiLearn.applyPending (proc.apvts, proc.params);
        const int prog = proc.pendingProgram.exchange (-1);
        if (prog >= 0) proc.setCurrentProgram (prog);
        proc.samples->requestSets ((int) std::lround (proc.synth.getParam (SmpSet)), (int) std::lround (proc.synth.getParam (SmpSetB)));
    }
    VoxeraProcessor& proc;
};

// ============================================================================ parameters
juce::AudioProcessorValueTreeState::ParameterLayout VoxeraProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < NumParams; ++i)
    {
        const ParamDef& d = paramDef (i);
        const juce::ParameterID pid { d.id, 1 };
        const juce::String unit (d.unit);
        switch (d.kind)
        {
            case PKind::Float:
            {
                juce::NormalisableRange<float> r (d.minV, d.maxV);
                if (d.centre > d.minV && d.centre < d.maxV && d.centre != 0.0f) r.setSkewForCentre (d.centre);
                auto attrs = juce::AudioParameterFloatAttributes().withLabel (unit)
                                 .withStringFromValueFunction ([unit] (float v, int)
                                 {
                                     if (unit == "Hz") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (v, v < 100 ? 1 : 0) + " Hz";
                                     if (unit == "s")  return v < 1.0f ? juce::String (v * 1000.0f, 0) + " ms" : juce::String (v, 2) + " s";
                                     if (unit == "ms") return juce::String (v, 0) + " ms";
                                     if (unit == "dB") return v <= -59.9f ? juce::String ("-inf dB") : juce::String (v, 1) + " dB";
                                     if (unit.isNotEmpty()) return juce::String (v, 2) + " " + unit;
                                     return juce::String (v, 2);
                                 });
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, r, d.defV, attrs));
                break;
            }
            case PKind::Int:
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, d.name, (int) d.minV, (int) d.maxV, (int) d.defV,
                                                                       juce::AudioParameterIntAttributes().withLabel (unit)));
                break;
            case PKind::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.defV > 0.5f));
                break;
            case PKind::Choice:
            {
                juce::StringArray items;
                for (int k = 0; d.choices[k] != nullptr; ++k) items.add (d.choices[k]);
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, items, (int) d.defV));
                break;
            }
        }
    }
    return layout;
}

VoxeraProcessor::VoxeraProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VOXERA", createLayout())
{
    rawPtrs.reset (new const std::atomic<float>*[NumParams]);
    for (int i = 0; i < NumParams; ++i)
    {
        params[(size_t) i] = apvts.getParameter (paramDef (i).id);
        jassert (params[(size_t) i] != nullptr);
        rawPtrs[(size_t) i] = apvts.getRawParameterValue (paramDef (i).id);
    }
    synth.setParameterPointers (rawPtrs.get());
    samples = std::make_unique<SampleManager> (synth);
    presets = std::make_unique<PresetManager> (apvts, params);
    events.reserve (4096);
    samples->requestSets ((int) paramDef (SmpSet).defV, (int) paramDef (SmpSetB).defV);
    samples->start();
    housekeeping = std::make_unique<Housekeeping> (*this);
}

VoxeraProcessor::~VoxeraProcessor()
{
    housekeeping.reset();
    samples.reset();
}

// ============================================================================ audio
void VoxeraProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    synth.prepare (sampleRate, samplesPerBlock);
    monoScratch.setSize (1, juce::jmax (1, samplesPerBlock));
}

void VoxeraProcessor::releaseResources() {}

bool VoxeraProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void VoxeraProcessor::convertMidi (const juce::MidiBuffer& midi, int numSamples)
{
    events.clear();
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int pos = juce::jlimit (0, juce::jmax (0, numSamples - 1), meta.samplePosition);
        const auto ch = (uint8_t) juce::jlimit (1, 16, m.getChannel());
        if (events.size() >= events.capacity() - 2) break; // never reallocate on the audio thread

        if (m.isNoteOn()) events.push_back ({ MidiEvent::NoteOn, ch, (uint8_t) m.getNoteNumber(), 0, m.getFloatVelocity(), pos });
        else if (m.isNoteOff()) events.push_back ({ MidiEvent::NoteOff, ch, (uint8_t) m.getNoteNumber(), 0, 0.0f, pos });
        else if (m.isPitchWheel()) events.push_back ({ MidiEvent::PitchBend, ch, 0, 0, (float) (m.getPitchWheelValue() - 8192) / 8192.0f, pos });
        else if (m.isChannelPressure()) events.push_back ({ MidiEvent::ChannelPressure, ch, 0, 0, (float) m.getChannelPressureValue() / 127.0f, pos });
        else if (m.isAftertouch()) events.push_back ({ MidiEvent::PolyPressure, ch, (uint8_t) m.getNoteNumber(), 0, (float) m.getAfterTouchValue() / 127.0f, pos });
        else if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const float v = (float) m.getControllerValue() / 127.0f;
            if (cc == 0) bankMsb = m.getControllerValue();
            else if (cc == 32) bankLsb = m.getControllerValue();
            midiLearn.handleCC (cc, v);
            events.push_back ({ MidiEvent::Controller, ch, (uint8_t) cc, 0, v, pos });
        }
        else if (m.isProgramChange())
            pendingProgram.store ((bankMsb * 128 + m.getProgramChangeNumber()) % kNumFactoryPresets);
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            events.push_back ({ MidiEvent::AllNotesOff, ch, 0, 0, 0.0f, pos });
        else if (m.isMidiClock())
        {
            const double t = sampleCounter + pos;
            if (clockLastSample >= 0.0)
            {
                const double iv = t - clockLastSample;
                if (iv > 0.0) clockInterval = clockInterval <= 0.0 ? iv : clockInterval * 0.9 + iv * 0.1;
            }
            clockLastSample = t;
            if (clockRunning) clockPpq += 1.0 / 24.0;
        }
        else if (m.isMidiStart()) { clockRunning = true; clockPpq = 0.0; }
        else if (m.isMidiContinue()) clockRunning = true;
        else if (m.isMidiStop()) clockRunning = false;
        else if (m.isSongPositionPointer()) clockPpq = m.getSongPositionPointerMidiBeat() / 4.0;
    }
    // events from one buffer are already time-ordered; keep them stable-sorted for safety
    std::stable_sort (events.begin(), events.end(), [] (const MidiEvent& a, const MidiEvent& b) { return a.sampleOffset < b.sampleOffset; });
}

void VoxeraProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    convertMidi (midi, n);
    midi.clear();

    Transport tr;
    bool hostTempo = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) { tr.bpm = *bpm; hostTempo = true; }
            if (auto ppq = pos->getPpqPosition()) { tr.ppqAtBlockStart = *ppq; tr.hasPpq = true; }
            tr.playing = pos->getIsPlaying();
        }
    if (! hostTempo && clockInterval > 0.0)
    {
        tr.bpm = 60.0 * currentSampleRate / (clockInterval * 24.0);
        tr.playing = clockRunning;
        tr.hasPpq = clockRunning;
        tr.ppqAtBlockStart = clockPpq;
    }
    lastBpm.store (tr.bpm);
    lastPlaying.store (tr.playing);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R != nullptr)
        synth.process (L, R, n, events.data(), (int) events.size(), tr);
    else
    {
        // mono output: render into scratch and fold down
        monoScratch.setSize (1, n, false, false, true);
        float* S = monoScratch.getWritePointer (0);
        synth.process (L, S, n, events.data(), (int) events.size(), tr);
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + S[i]);
    }
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    sampleCounter += n;
}

// ============================================================================ programs
void VoxeraProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return;
    currentProgram = index;
    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr && juce::MessageManager::getInstance()->isThisTheMessageThread())
    {
        presets->loadFactory (index);
        uiPresetChangedCounter.fetch_add (1);
    }
    else pendingProgram.store (index);
}

const juce::String VoxeraProcessor::getProgramName (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return {};
    return presets->all()[index].name;
}

// ============================================================================ pattern memory
void VoxeraProcessor::storePattern (int slot)
{
    slot = juce::jlimit (0, 3, slot);
    for (int k = 0; k < kNumSeqSteps; ++k)
    {
        pattern[slot][k][0] = synth.getParam (seqParam (k, Seq_V1));
        pattern[slot][k][1] = synth.getParam (seqParam (k, Seq_P1));
        pattern[slot][k][2] = synth.getParam (seqParam (k, Seq_R1));
    }
    patternValid[slot] = true;
}

void VoxeraProcessor::recallPattern (int slot)
{
    slot = juce::jlimit (0, 3, slot);
    if (! patternValid[slot]) return;
    for (int k = 0; k < kNumSeqSteps; ++k)
        for (int f = 0; f < 3; ++f)
        {
            const int id = seqParam (k, f == 0 ? Seq_V1 : (f == 1 ? Seq_P1 : Seq_R1));
            auto* prm = params[(size_t) id];
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (pattern[slot][k][f]));
            prm->endChangeGesture();
        }
}

// ============================================================================ state
void VoxeraProcessor::resetParametersToDefault()
{
    for (auto* p : params) if (p) p->setValueNotifyingHost (p->getDefaultValue());
}

void VoxeraProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    juce::ValueTree extra ("VOXERA_EXTRA");
    extra.setProperty ("formatVersion", 1, nullptr);
    extra.setProperty ("pluginVersion", JucePlugin_VersionString, nullptr);
    extra.setProperty ("midiMap", midiLearn.toString(), nullptr);
    extra.setProperty ("presetName", presets->currentName(), nullptr);
    extra.setProperty ("uiScale", uiScale, nullptr);
    for (int u = 0; u < 2; ++u) extra.setProperty ("userSample" + juce::String (u), samples->getUserFile (u).getFullPathName(), nullptr);
    juce::StringArray pat;
    for (int s = 0; s < 4; ++s)
    {
        if (! patternValid[s]) { pat.add ("-"); continue; }
        juce::StringArray v;
        for (int k = 0; k < kNumSeqSteps; ++k) for (int f = 0; f < 3; ++f) v.add (juce::String (pattern[s][k][f], 4));
        pat.add (v.joinIntoString (","));
    }
    extra.setProperty ("patterns", pat.joinIntoString ("|"), nullptr);
    auto existing = state.getChildWithName ("VOXERA_EXTRA");
    if (existing.isValid()) state.removeChild (existing, nullptr);
    state.addChild (extra, -1, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void VoxeraProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    // parameters missing from older sessions fall back to their defaults
    resetParametersToDefault();
    auto extra = tree.getChildWithName ("VOXERA_EXTRA");
    if (extra.isValid()) tree.removeChild (extra, nullptr);
    apvts.replaceState (tree);
    if (extra.isValid())
    {
        midiLearn.fromString (extra.getProperty ("midiMap").toString());
        presets->setCurrentName (extra.getProperty ("presetName", "Init").toString());
        uiScale = juce::jlimit (0.5f, 1.5f, (float) extra.getProperty ("uiScale", 1.0f));
        for (int u = 0; u < 2; ++u)
        {
            const juce::File f (extra.getProperty ("userSample" + juce::String (u)).toString());
            if (f.existsAsFile()) samples->setUserFile (u, f);
        }
        const auto pats = juce::StringArray::fromTokens (extra.getProperty ("patterns").toString(), "|", "");
        for (int s = 0; s < 4 && s < pats.size(); ++s)
        {
            const auto v = juce::StringArray::fromTokens (pats[s], ",", "");
            patternValid[s] = v.size() == kNumSeqSteps * 3;
            if (patternValid[s])
                for (int k = 0; k < kNumSeqSteps; ++k) for (int f = 0; f < 3; ++f) pattern[s][k][f] = v[k * 3 + f].getFloatValue();
        }
    }
    uiPresetChangedCounter.fetch_add (1);
}

juce::AudioProcessorEditor* VoxeraProcessor::createEditor() { return new VoxeraEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoxeraProcessor(); }
