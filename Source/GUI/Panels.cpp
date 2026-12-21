#include "Panels.h"
#include "../Utilities/Paths.h"

namespace vox::ui
{
// ============================================================================ main page layout
namespace L
{
constexpr int W = kBaseW, H = kBaseH - kHeaderH;
constexpr int heroTop = 10, heroBottom = 318;
constexpr int mixTop = 328, mixBottom = 470;
constexpr int botTop = 480;
const juce::Rectangle<int> filterCol { 36, heroTop, 212, heroBottom - heroTop };
const juce::Rectangle<int> voiceCol  { 258, heroTop, 160, heroBottom - heroTop };
const juce::Rectangle<int> centreCol { 430, heroTop, 420, heroBottom - heroTop };
const juce::Rectangle<int> fxCol     { 862, heroTop, 160, heroBottom - heroTop };
const juce::Rectangle<int> styleCol  { 1034, heroTop, 210, heroBottom - heroTop };
inline juce::Rectangle<int> mixStrip (int k) { return { 36 + k * 404, mixTop, 396, mixBottom - mixTop }; }
const juce::Rectangle<int> fenv { 36, botTop, 250, H - botTop - 8 };
const juce::Rectangle<int> arp  { 300, botTop, 680, H - botTop - 8 };
const juce::Rectangle<int> aenv { 994, botTop, 250, H - botTop - 8 };
} // namespace L

void MainBackdrop::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    VoxLookAndFeel::drawPanelBackground (g, r);
    // wood cheeks
    VoxLookAndFeel::drawWood (g, { 0, 0, 24, (float) L::botTop - 4 }, 7);
    VoxLookAndFeel::drawWood (g, { (float) L::W - 24, 0, 24, (float) L::botTop - 4 }, 19);
    // bottom strip with a warm/cool glow
    auto bot = juce::Rectangle<float> (0, (float) L::botTop - 4, (float) L::W, r.getBottom() - (float) L::botTop + 4);
    g.setColour (colours::panelDeep);
    g.fillRect (bot);
    juce::ColourGradient warm (colours::accent.withAlpha (0.10f), bot.getRight(), bot.getCentreY(), juce::Colours::transparentBlack, bot.getRight() - 520, bot.getCentreY(), true);
    g.setGradientFill (warm); g.fillRect (bot);
    juce::ColourGradient cool (colours::accent2.withAlpha (0.06f), bot.getX(), bot.getCentreY(), juce::Colours::transparentBlack, bot.getX() + 520, bot.getCentreY(), true);
    g.setGradientFill (cool); g.fillRect (bot);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawHorizontalLine (L::botTop - 4, 0, (float) L::W);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawHorizontalLine (L::botTop - 3, 0, (float) L::W);

    // screws
    for (auto p : { juce::Point<float> (46, 22), juce::Point<float> (1234, 22), juce::Point<float> (46, 306), juce::Point<float> (1234, 306) })
        VoxLookAndFeel::drawScrew (g, p, 7.0f);

    // column dividers
    g.setColour (colours::line.withAlpha (0.8f));
    for (int x : { 252, 424, 856, 1028 }) g.drawVerticalLine (x, (float) L::heroTop + 24, (float) L::heroBottom - 18);

    // section captions
    auto cap = [&] (juce::Rectangle<int> c, const char* t) { VoxLookAndFeel::drawSectionLabel (g, c.toFloat().removeFromTop (22), t); };
    cap (L::filterCol, "MASTER FILTER");
    cap (L::voiceCol, "VOICE");
    cap (L::fxCol, "FX");
    cap (L::styleCol, "STYLE");

    // layer mixer frame
    for (int k = 0; k < 3; ++k)
    {
        auto s = L::mixStrip (k).toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (s, 6.0f);
        g.setColour (colours::line);
        g.drawRoundedRectangle (s.reduced (0.5f), 6.0f, 1.0f);
        static const char* names[3] = { "ENGINE 1  ANALOG", "ENGINE 2  VOCAL SAMPLER", "ENGINE 3  FORMANT MORPH" };
        g.setColour (colours::text.withAlpha (0.9f));
        g.setFont (Fonts::bold (11.0f).withExtraKerningFactor (0.08f));
        g.drawText (names[k], s.reduced (12, 6).removeFromTop (16).withTrimmedLeft (64), juce::Justification::centredLeft);
    }
    g.setColour (colours::textDim);
    g.setFont (Fonts::bold (9.5f));
    g.drawText ("LAYER MIXER", juce::Rectangle<float> (36, (float) L::mixTop - 12, 200, 12), juce::Justification::centredLeft);

    VoxLookAndFeel::drawSectionLabel (g, L::fenv.toFloat().removeFromTop (18), "FILTER ENVELOPE");
    VoxLookAndFeel::drawSectionLabel (g, L::arp.toFloat().removeFromTop (18), "ARPEGGIATOR");
    VoxLookAndFeel::drawSectionLabel (g, L::aenv.toFloat().removeFromTop (18), "AMP ENVELOPE");
}

MainPage::MainPage (Ctx& c)
    : ctx (c),
      mfOn (c, MfOn, "ON"),
      mfType (c, MfType, { "BAND PASS", "HIGH PASS", "LP24", "LP12", "LADDER" }, { 3, 2, 1, 0, 5 }),
      mfCutoff (c, MfCutoff, "Cutoff"), mfReso (c, MfReso, "Resonance"), mfDrive (c, MfDrive, "Drive"),
      ooze (c, Macro1, "Ooze", Knob::Ivory), motion (c, Macro2, "Motion"), spread (c, Spread, "Spread", Knob::Ivory),
      orb (c),
      e1On (c, E1_On, "ANALOG"), e2On (c, E2_On, "SAMPLER"), e3On (c, E3_On, "FORMANT"),
      verb (c, RvbMix, "Verb", Knob::Ivory), echo (c, DlyMix, "Echo", Knob::Ivory), stutter (c, StuMix, "Stutter"),
      stutterOn (c, StuOn, "", true),
      mode (c, PlayMode, "Mode"), glide (c, Glide, "Glide"), width (c, WidWidth, "Width"),
      ampLink (c, AmpLink, "GLOBAL AMP ENV"),
      arpOn (c, ArpOn, "", true),
      arpRate (c, ArpDiv, "Rate"), arpSwing (c, ArpSwing, "Swing"), arpGate (c, ArpGate, "Gate"), arpOct (c, ArpOct, "Octave"),
      arpMode (c, ArpMode, "Pattern")
{
    addAndMakeVisible (backdrop);
    for (juce::Component* comp : std::initializer_list<juce::Component*> { &mfOn, &mfType, &mfCutoff, &mfReso, &mfDrive, &ooze, &motion, &spread, &orb,
                                 &e1On, &e2On, &e3On, &verb, &echo, &stutter, &stutterOn, &mode, &glide, &width, &ampLink,
                                 &arpOn, &arpRate, &arpSwing, &arpGate, &arpOct, &arpMode })
        addAndMakeVisible (comp);

    for (int e = 0; e < 3; ++e)
    {
        auto* t = mixToggles.add (new Toggle (c, engineParam (e, E1_On), ""));
        addAndMakeVisible (t);
        const int ids[10] = { E1_Vol, E1_Pan, E1_Width, E1_Send, E1_Oct, E1_Semi, E1_A, E1_D, E1_S, E1_R };
        const char* caps[10] = { "Vol", "Pan", "Width", "FX", "Oct", "Semi", "A", "D", "S", "R" };
        for (int k = 0; k < 10; ++k)
        {
            auto* kn = mixKnobs.add (new Knob (c, engineParam (e, ids[k]), caps[k], Knob::Mini));
            addAndMakeVisible (kn);
        }
    }
    const char* adsr[4] = { "A", "D", "S", "R" };
    for (int k = 0; k < 4; ++k)
    {
        addAndMakeVisible (filterEnv.add (new Fader (c, Env1_A + k, adsr[k])));
        addAndMakeVisible (ampEnv.add (new Fader (c, AmpA + k, adsr[k])));
    }
}

void MainPage::resized()
{
    backdrop.setBounds (getLocalBounds());
    // filter column
    auto f = L::filterCol;
    mfOn.setBounds (f.getX() + 6, f.getY() + 26, 50, 18);
    mfCutoff.setBounds (f.getX() + 92, f.getY() + 30, 92, 104);
    mfType.setBounds (f.getX() + 2, f.getY() + 120, 96, 120);
    mfReso.setBounds (f.getX() + 112, f.getY() + 146, 82, 86);
    mfDrive.setBounds (f.getX() + 92, f.getY() + 232, 74, 72);
    // voice
    auto v = L::voiceCol;
    ooze.setBounds (v.getX() + 40, v.getY() + 28, 86, 92);
    motion.setBounds (v.getX() + 12, v.getY() + 126, 78, 84);
    spread.setBounds (v.getX() + 66, v.getY() + 214, 82, 90);
    // centre
    auto cc = L::centreCol;
    orb.setBounds (cc.withTrimmedBottom (34));
    const int bw = 92;
    const int bx = cc.getCentreX() - (bw * 3 + 20) / 2;
    e1On.setBounds (bx, cc.getBottom() - 28, bw, 22);
    e2On.setBounds (bx + bw + 10, cc.getBottom() - 28, bw, 22);
    e3On.setBounds (bx + 2 * (bw + 10), cc.getBottom() - 28, bw, 22);
    // fx
    auto x = L::fxCol;
    verb.setBounds (x.getX() + 38, x.getY() + 28, 86, 92);
    stutter.setBounds (x.getX() + 60, x.getY() + 126, 78, 84);
    stutterOn.setBounds (x.getX() + 18, x.getY() + 146, 26, 40);
    echo.setBounds (x.getX() + 22, x.getY() + 214, 86, 90);
    // style
    auto s = L::styleCol;
    mode.setBounds (s.getX() + 66, s.getY() + 28, 92, 100);
    glide.setBounds (s.getX() + 18, s.getY() + 128, 84, 88);
    width.setBounds (s.getX() + 112, s.getY() + 212, 84, 92);
    // mixer
    for (int e = 0; e < 3; ++e)
    {
        auto strip = L::mixStrip (e).reduced (10, 6);
        mixToggles[e]->setBounds (strip.getX(), strip.getY() + 1, 56, 18);
        auto knobs = strip.withTrimmedTop (22).reduced (0, 2);
        const int kw = knobs.getWidth() / 10;
        for (int k = 0; k < 10; ++k) mixKnobs[e * 10 + k]->setBounds (knobs.getX() + k * kw, knobs.getY(), kw, knobs.getHeight());
    }
    ampLink.setBounds (1100, L::mixTop - 15, 150, 14);
    // bottom
    auto fe = L::fenv.withTrimmedTop (24).reduced (20, 4);
    auto ae = L::aenv.withTrimmedTop (24).reduced (20, 4);
    for (int k = 0; k < 4; ++k)
    {
        filterEnv[k]->setBounds (fe.getX() + k * fe.getWidth() / 4, fe.getY(), fe.getWidth() / 4, fe.getHeight());
        ampEnv[k]->setBounds (ae.getX() + k * ae.getWidth() / 4, ae.getY(), ae.getWidth() / 4, ae.getHeight());
    }
    auto a = L::arp.withTrimmedTop (26);
    arpOn.setBounds (a.getX() + 40, a.getY() + 50, 26, 44);
    const int kx = a.getX() + 110, kw2 = 104;
    arpRate.setBounds (kx, a.getY() + 20, kw2, 116);
    arpSwing.setBounds (kx + kw2 + 10, a.getY() + 20, kw2, 116);
    arpGate.setBounds (kx + 2 * (kw2 + 10), a.getY() + 20, kw2, 116);
    arpOct.setBounds (kx + 3 * (kw2 + 10), a.getY() + 20, kw2, 116);
    arpMode.setBounds (a.getRight() - 106, a.getY() + 56, 96, 40);
}

void MainPage::tick() { orb.tick(); }

// ============================================================================ sources page
static juce::Array<int> range (int first, int last) { juce::Array<int> a; for (int i = first; i <= last; ++i) a.add (i); return a; }
static juce::Array<int> engineCommon (int e)
{
    juce::Array<int> a;
    for (int id : { E1_On, E1_Vol, E1_Pan, E1_Width, E1_Oct, E1_Semi, E1_Fine, E1_VelSens, E1_A, E1_D, E1_S, E1_R, E1_Route, E1_Send })
        a.add (engineParam (e, id));
    return a;
}
static juce::Array<int> engineFilter (int e)
{
    juce::Array<int> a;
    for (int id = E1_FType; id <= E1_FMorph; ++id) a.add (engineParam (e, id));
    return a;
}

SourcesPage::SourcesPage (Ctx& c) : ctx (c), waveA (c, 0), waveB (c, 1)
{
    for (auto* s : { &s1, &s2, &s3 }) addAndMakeVisible (s);
    s2.tint = colours::accent2;
    auto addGrid = [&] (const juce::String& title, const juce::Array<int>& ids, int cols)
    {
        auto* sec = subs.add (new Section (title));
        sec->tint = colours::textDim;
        addAndMakeVisible (sec);
        auto* g = grids.add (new ParamGrid (c, ids, cols, Knob::Mini));
        addAndMakeVisible (g);
    };
    // engine 1
    addGrid ("Oscillators", range (Osc1Wave, CrossMod), 7);
    addGrid ("Engine", engineCommon (0), 7);
    addGrid ("Filter", engineFilter (0), 5);
    // engine 2
    addGrid ("Sample", range (SmpSet, GrainRand), 7);
    addGrid ("Engine", engineCommon (1), 7);
    addGrid ("Filter", engineFilter (1), 5);
    // engine 3
    addGrid ("Voice Model", range (FmX, FmEnsemble), 6);
    addGrid ("Engine", engineCommon (2), 7);
    addGrid ("Filter", engineFilter (2), 5);

    addAndMakeVisible (waveA); addAndMakeVisible (waveB);
    addAndMakeVisible (loadUser1); addAndMakeVisible (loadUser2);
    loadUser1.onClick = [this] { loadUser (0); };
    loadUser2.onClick = [this] { loadUser (1); };
    loadUser1.setTooltip ("Load a WAV/AIFF/FLAC into 'User Slot 1' (choose it as Sample Set A or B)");
    loadUser2.setTooltip ("Load a WAV/AIFF/FLAC into 'User Slot 2'");
}

void SourcesPage::loadUser (int slot)
{
    chooser = std::make_unique<juce::FileChooser> ("Load vocal sample", paths::userSamples(), "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, slot] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        ctx.proc.samples->setUserFile (slot, f);
        setParamValue (ctx, slot == 0 ? SmpSet : SmpSetB, (float) (kFirstUserSet + slot));
    });
}

void SourcesPage::resized()
{
    auto r = getLocalBounds().reduced (12);
    const int colW = (r.getWidth() - 24) / 3;
    Section* secs[3] = { &s1, &s2, &s3 };
    for (int e = 0; e < 3; ++e)
    {
        auto col = juce::Rectangle<int> (r.getX() + e * (colW + 12), r.getY(), colW, r.getHeight());
        secs[e]->setBounds (col);
        auto in = secs[e]->content().translated (col.getX(), col.getY()).withTrimmedTop (4);
        auto place = [&] (int gi, int height)
        {
            auto area = in.removeFromTop (height);
            subs[gi]->setBounds (area);
            grids[gi]->setBounds (area.reduced (6).withTrimmedTop (16));
            in.removeFromTop (6);
        };
        if (e == 1)
        {
            auto wv = in.removeFromTop (66);
            waveA.setBounds (wv.removeFromLeft (wv.getWidth() / 2 - 3));
            waveB.setBounds (wv.withTrimmedLeft (6));
            auto bt = in.removeFromTop (30).reduced (0, 3);
            loadUser1.setBounds (bt.removeFromLeft (bt.getWidth() / 2 - 3));
            loadUser2.setBounds (bt.withTrimmedLeft (6));
            in.removeFromTop (4);
            place (e * 3 + 0, 214);
        }
        else place (e * 3 + 0, e == 0 ? 314 : 314);
        place (e * 3 + 1, 150);
        place (e * 3 + 2, in.getHeight());
    }
}

void SourcesPage::tick() { waveA.tick(); waveB.tick(); }

// ============================================================================ modulation page
ModulationPage::ModulationPage (Ctx& c) : ctx (c), graph (c)
{
    for (int l = 0; l < kNumLfos; ++l)
    {
        auto* sec = lfoSections.add (new Section ("LFO " + juce::String (l + 1)));
        sec->tint = colours::accent2;
        addAndMakeVisible (sec);
        juce::Array<int> ids;
        for (int id = Lfo1_Wave; id <= Lfo1_Stereo; ++id) ids.add (lfoParam (l, id));
        addAndMakeVisible (lfoGrids.add (new ParamGrid (c, ids, 9, Knob::Mini)));
        juce::Array<int> steps;
        for (int k = 0; k < kLfoCustomSteps; ++k) steps.add (lfoParam (l, Lfo1_S1 + k));
        addAndMakeVisible (lfoSteps.add (new StepBars (c, steps, true, colours::accent2, "CUSTOM STEPS")));
        addAndMakeVisible (lfoScopes.add (new LfoScope (c, l)));
    }
    const char* envNames[3] = { "Env 1 - Filter", "Env 2", "Env 3" };
    for (int m = 0; m < 3; ++m)
    {
        auto* sec = envSections.add (new Section (envNames[m]));
        addAndMakeVisible (sec);
        juce::Array<int> ids;
        for (int id = Env1_A; id <= Env1_R; ++id) ids.add (envParam (m, id));
        addAndMakeVisible (envGrids.add (new ParamGrid (c, ids, 4, Knob::Mini)));
    }
    addAndMakeVisible (matrixSection);
    rows.resize (kNumModSlots);
    for (int k = 0; k < kNumModSlots; ++k)
    {
        auto& row = rows[(size_t) k];
        row.on = std::make_unique<Toggle> (c, modParam (k, Mod1_On), juce::String (k + 1));
        row.src = std::make_unique<Choice> (c, modParam (k, Mod1_Src));
        row.dst = std::make_unique<Choice> (c, modParam (k, Mod1_Dst));
        row.pol = std::make_unique<Choice> (c, modParam (k, Mod1_Pol));
        row.curve = std::make_unique<Choice> (c, modParam (k, Mod1_Curve));
        row.amt = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
        row.amt->getProperties().set ("bipolar", true);
        row.amt->setPopupDisplayEnabled (true, true, nullptr);
        row.amt->setDoubleClickReturnValue (true, 0.0);
        row.amtAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (c.apvts, paramDef (modParam (k, Mod1_Amt)).id, *row.amt);
        for (juce::Component* comp : std::initializer_list<juce::Component*> { row.on.get(), row.src.get(), row.dst.get(), row.pol.get(), row.curve.get(), row.amt.get() })
            addAndMakeVisible (comp);
    }
    addAndMakeVisible (graph);
}

void ModulationPage::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto left = r.removeFromLeft (590);
    r.removeFromLeft (12);
    auto envRow = left.removeFromBottom (128);
    const int lh = (left.getHeight() - 3 * 6) / 4;
    for (int l = 0; l < kNumLfos; ++l)
    {
        auto a = left.removeFromTop (lh);
        left.removeFromTop (6);
        lfoSections[l]->setBounds (a);
        auto in = a.reduced (8).withTrimmedTop (16);
        auto right = in.removeFromRight (150);
        lfoScopes[l]->setBounds (right.removeFromTop (30).reduced (2));
        lfoSteps[l]->setBounds (right.reduced (2));
        lfoGrids[l]->setBounds (in);
    }
    envRow.removeFromTop (6);
    const int ew = (envRow.getWidth() - 12) / 3;
    for (int m = 0; m < 3; ++m)
    {
        auto a = juce::Rectangle<int> (envRow.getX() + m * (ew + 6), envRow.getY(), ew, envRow.getHeight());
        envSections[m]->setBounds (a);
        envGrids[m]->setBounds (a.reduced (8).withTrimmedTop (16));
    }
    matrixSection.setBounds (r);
    auto in = r.reduced (10).withTrimmedTop (20);
    graph.setBounds (in.removeFromBottom (150));
    in.removeFromBottom (6);
    const int rh = in.getHeight() / kNumModSlots;
    for (int k = 0; k < kNumModSlots; ++k)
    {
        auto row = in.removeFromTop (rh).reduced (0, 2);
        auto& rw = rows[(size_t) k];
        rw.on->setBounds (row.removeFromLeft (40));
        rw.src->setBounds (row.removeFromLeft (130).reduced (2, 0));
        rw.dst->setBounds (row.removeFromLeft (140).reduced (2, 0));
        rw.curve->setBounds (row.removeFromRight (96).reduced (2, 0));
        rw.pol->setBounds (row.removeFromRight (86).reduced (2, 0));
        rw.amt->setBounds (row.reduced (4, 0));
    }
}

void ModulationPage::tick()
{
    for (auto* s : lfoScopes) s->tick();
    if (++graphCounter % 10 == 0) graph.repaint();
}

// ============================================================================ effects page
EffectsPage::EffectsPage (Ctx& c) : ctx (c), route (c, FxRoute, "Routing")
{
    addAndMakeVisible (routing);
    addAndMakeVisible (route);
    for (int s = 0; s < kNumFx; ++s) addAndMakeVisible (slots.add (new Choice (c, FxSlot1 + s, juce::String (s + 1))));
    struct Def { const char* name; int on, first, last; };
    const Def defs[kNumFx] = {
        { "Reverb", RvbOn, RvbMix, RvbWidth }, { "Stereo Delay", DlyOn, DlyMix, DlySpread }, { "Tape Delay", TdlOn, TdlMix, TdlTone },
        { "Chorus", ChoOn, ChoMix, ChoWidth }, { "Flanger", FlaOn, FlaMix, FlaManual }, { "Phaser", PhaOn, PhaMix, PhaStages },
        { "Analog Saturation", SatOn, SatMix, SatBias }, { "Distortion", DstOn, DstMix, DstOut }, { "Bit Crusher", CrsOn, CrsMix, CrsJitter },
        { "Stutter / Buffer Shaper", StuOn, StuMix, StuPattern }, { "Glitch", GliOn, GliMix, GliStop }, { "Analog Drift", DrfOn, DrfMix, DrfNoise },
        { "Stereo Widener", WidOn, WidWidth, WidMonoLo }, { "Multimode EQ", EqOn, EqLowG, EqHiCut }, { "Compressor", CmpOn, CmpMix, CmpKnee },
        { "Granular Texture", GrnOn, GrnMix, GrnFreeze } };
    for (int k = 0; k < kNumFx; ++k)
    {
        auto* sec = cards.add (new Section (defs[k].name));
        addAndMakeVisible (sec);
        addAndMakeVisible (onButtons.add (new Toggle (c, defs[k].on, "ON")));
        const auto ids = range (defs[k].first, defs[k].last);
        addAndMakeVisible (grids.add (new ParamGrid (c, ids, ids.size() > 6 ? (ids.size() + 1) / 2 : ids.size(), Knob::Mini)));
    }
}

void EffectsPage::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto top = r.removeFromTop (70);
    routing.setBounds (top);
    auto in = top.reduced (10).withTrimmedTop (14);
    route.setBounds (in.removeFromLeft (110).reduced (2, 0));
    const int sw = in.getWidth() / kNumFx;
    for (int s = 0; s < kNumFx; ++s) slots[s]->setBounds (in.getX() + s * sw, in.getY(), sw - 3, in.getHeight());
    r.removeFromTop (8);
    const int cw = (r.getWidth() - 3 * 8) / 4, ch = (r.getHeight() - 3 * 8) / 4;
    for (int k = 0; k < kNumFx; ++k)
    {
        auto a = juce::Rectangle<int> (r.getX() + (k % 4) * (cw + 8), r.getY() + (k / 4) * (ch + 8), cw, ch);
        cards[k]->setBounds (a);
        onButtons[k]->setBounds (a.getRight() - 52, a.getY() + 5, 44, 16);
        grids[k]->setBounds (a.reduced (6).withTrimmedTop (18));
    }
}

// ============================================================================ sequencer page
static juce::Array<int> seqParams (int first)
{
    juce::Array<int> a;
    for (int k = 0; k < kNumSeqSteps; ++k) a.add (seqParam (k, first));
    return a;
}

SequencerPage::SequencerPage (Ctx& c)
    : ctx (c), arpGrid (c, range (ArpOn, ArpRetrig), 12), seqGrid (c, range (SeqOn, SeqSmooth), 5),
      values (c, seqParams (Seq_V1), true, colours::accent, "STEP VALUES"),
      probs (c, seqParams (Seq_P1), false, colours::accent2, "STEP PROBABILITY"),
      ratchets (c)
{
    for (juce::Component* comp : std::initializer_list<juce::Component*> { &arpSection, &seqSection, &arpGrid, &seqGrid, &values, &probs, &ratchets })
        addAndMakeVisible (comp);
    for (int s = 0; s < 4; ++s)
    {
        store[s].setButtonText ("Store " + juce::String (s + 1));
        recall[s].setButtonText ("Recall " + juce::String (s + 1));
        store[s].onClick = [this, s] { ctx.proc.storePattern (s); };
        recall[s].onClick = [this, s] { ctx.proc.recallPattern (s); };
        store[s].setTooltip ("Store the current 16 steps in pattern memory " + juce::String (s + 1));
        recall[s].setTooltip ("Recall pattern memory " + juce::String (s + 1));
        addAndMakeVisible (store[s]); addAndMakeVisible (recall[s]);
    }
}

void SequencerPage::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto a = r.removeFromTop (150);
    arpSection.setBounds (a);
    arpGrid.setBounds (a.reduced (10).withTrimmedTop (18));
    r.removeFromTop (8);
    seqSection.setBounds (r);
    auto in = r.reduced (10).withTrimmedTop (18);
    auto top = in.removeFromTop (96);
    auto mem = top.removeFromRight (420);
    seqGrid.setBounds (top);
    const int bw = mem.getWidth() / 4;
    for (int s = 0; s < 4; ++s)
    {
        store[s].setBounds (mem.getX() + s * bw + 4, mem.getY() + 16, bw - 8, 28);
        recall[s].setBounds (mem.getX() + s * bw + 4, mem.getY() + 52, bw - 8, 28);
    }
    in.removeFromTop (8);
    ratchets.setBounds (in.removeFromBottom (26));
    in.removeFromBottom (6);
    probs.setBounds (in.removeFromBottom (110));
    in.removeFromBottom (6);
    values.setBounds (in);
}

void SequencerPage::tick()
{
    const int step = ctx.proc.synth.seqStep.load();
    const int len = (int) std::lround (getParamValue (ctx, SeqLen));
    values.setActiveStep (step); probs.setActiveStep (step);
    values.setLength (len); probs.setLength (len);
    values.repaint(); probs.repaint(); ratchets.repaint();
    for (int s = 0; s < 4; ++s) recall[s].setEnabled (ctx.proc.patternUsed (s));
}

// ============================================================================ presets page
PresetsPage::PresetsPage (Ctx& c) : ctx (c)
{
    addAndMakeVisible (list);
    list.setRowHeight (24);
    list.setColour (juce::ListBox::backgroundColourId, colours::panelDeep);
    addAndMakeVisible (category);
    category.addItemList (ctx.proc.presets->categories(), 1);
    category.setSelectedItemIndex (0, juce::dontSendNotification);
    category.onChange = [this] { refreshList(); };
    addAndMakeVisible (search);
    search.setTextToShowWhenEmpty ("Search presets...", colours::textDim);
    search.addListener (this);
    for (auto* b : { &bLoad, &bSave, &bRename, &bDelete, &bDuplicate, &bImport, &bExport, &bFav, &bInit, &bFolder }) addAndMakeVisible (b);
    addAndMakeVisible (info);
    info.setColour (juce::Label::textColourId, colours::textDim);
    info.setJustificationType (juce::Justification::topLeft);
    info.setFont (Fonts::regular (12.0f));

    auto& pm = *ctx.proc.presets;
    bLoad.onClick = [this] { if (ctx.proc.presets->load (selectedEntry())) ctx.proc.uiPresetChangedCounter.fetch_add (1); };
    bInit.onClick = [this] { ctx.proc.presets->loadInit(); ctx.proc.uiPresetChangedCounter.fetch_add (1); };
    bFav.onClick = [this] { ctx.proc.presets->toggleFavourite (selectedEntry()); refreshList(); };
    bDelete.onClick = [this]
    {
        const int e = selectedEntry();
        if (e < 0) return;
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Delete preset",
                                            "Move \"" + ctx.proc.presets->all()[e].name + "\" to the trash?", "Delete", "Cancel", this,
                                            juce::ModalCallbackFunction::create ([this, e] (int r)
                                            {
                                                if (r == 0) return;
                                                showMessage (ctx.proc.presets->remove (e));
                                                refreshList();
                                            }));
    };
    bDuplicate.onClick = [this] { showMessage (ctx.proc.presets->duplicate (selectedEntry())); refreshList(); };
    bRename.onClick = [this]
    {
        const int e = selectedEntry();
        if (e < 0) return;
        auto* w = new juce::AlertWindow ("Rename preset", "New name:", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", ctx.proc.presets->all()[e].name);
        w->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w, e] (int r)
        {
            if (r == 1) { showMessage (ctx.proc.presets->rename (e, w->getTextEditorContents ("name"))); refreshList(); }
        }), true);
    };
    bSave.onClick = [this] { if (onSaveRequest) onSaveRequest(); };
    bImport.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import VOXERA preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.voxpreset");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                              [this] (const juce::FileChooser& fc)
                              {
                                  juce::String err;
                                  for (auto& f : fc.getResults()) { auto e = ctx.proc.presets->importFile (f); if (e.isNotEmpty()) err = e; }
                                  showMessage (err);
                                  refreshList();
                              });
    };
    bExport.onClick = [this]
    {
        const int e = selectedEntry();
        if (e < 0) return;
        const auto name = PresetManager::sanitiseFileName (ctx.proc.presets->all()[e].name);
        chooser = std::make_unique<juce::FileChooser> ("Export preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (name + ".voxpreset"), "*.voxpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, e] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f != juce::File()) showMessage (ctx.proc.presets->exportEntry (e, f));
                              });
    };
    bFolder.onClick = [] { paths::userPresets().startAsProcess(); };
    juce::ignoreUnused (pm);
    refreshList();
}

void PresetsPage::showMessage (const juce::String& m)
{
    if (m.isNotEmpty() && m != "exists")
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "VOXERA", m, "OK", this);
}

void PresetsPage::refreshList()
{
    visible = ctx.proc.presets->filtered (search.getText(), category.getText());
    list.updateContent();
    list.repaint();
}

int PresetsPage::selectedEntry() const
{
    const int row = list.getSelectedRow();
    return juce::isPositiveAndBelow (row, visible.size()) ? visible[row] : -1;
}

void PresetsPage::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (! juce::isPositiveAndBelow (row, visible.size())) return;
    const auto& e = ctx.proc.presets->all()[visible[row]];
    const bool isCurrent = visible[row] == ctx.proc.presets->currentIndex();
    if (selected) g.fillAll (colours::accent.withAlpha (0.22f));
    else if (row % 2) g.fillAll (juce::Colours::white.withAlpha (0.02f));
    g.setColour (isCurrent ? colours::accent : colours::text);
    g.setFont (isCurrent ? Fonts::bold (13.0f) : Fonts::regular (13.0f));
    g.drawText (e.name, 30, 0, w / 2, h, juce::Justification::centredLeft);
    g.setColour (colours::textDim);
    g.setFont (Fonts::regular (12.0f));
    g.drawText (e.category + (e.factory ? "" : "  - user"), w / 2, 0, w / 2 - 12, h, juce::Justification::centredRight);
    g.setColour (e.favourite ? colours::accent : colours::line);
    g.setFont (Fonts::bold (14.0f));
    g.drawText (e.favourite ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"), 6, 0, 20, h, juce::Justification::centred);
}

void PresetsPage::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (e.x < 26 && juce::isPositiveAndBelow (row, visible.size())) { ctx.proc.presets->toggleFavourite (visible[row]); refreshList(); }
}

void PresetsPage::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, visible.size()) && ctx.proc.presets->load (visible[row])) ctx.proc.uiPresetChangedCounter.fetch_add (1);
}

void PresetsPage::paint (juce::Graphics& g)
{
    g.setColour (colours::textDim);
    g.setFont (Fonts::bold (10.0f));
    g.drawText ("CATEGORY", 16, 10, 200, 14, juce::Justification::centredLeft);
}

void PresetsPage::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto left = r.removeFromLeft (230);
    category.setBounds (left.removeFromTop (44).withTrimmedTop (16));
    left.removeFromTop (10);
    for (auto* b : { &bLoad, &bSave, &bRename, &bDuplicate, &bDelete, &bFav, &bImport, &bExport, &bInit, &bFolder })
    {
        b->setBounds (left.removeFromTop (32).reduced (0, 2));
        if (b == &bFav || b == &bExport) left.removeFromTop (10);
    }
    left.removeFromTop (12);
    info.setBounds (left);
    r.removeFromLeft (12);
    search.setBounds (r.removeFromTop (30));
    r.removeFromTop (8);
    list.setBounds (r);
}

void PresetsPage::tick()
{
    const int c = ctx.proc.uiPresetChangedCounter.load();
    if (c != lastCounter) { lastCounter = c; list.repaint(); }
    int user = 0;
    for (auto& e : ctx.proc.presets->all()) if (! e.factory) ++user;
    info.setText ("Current: " + ctx.proc.presets->currentName() + (ctx.proc.presets->isDirty() ? " (edited)" : "") +
                  "\n\nFactory presets: " + juce::String (kNumFactoryPresets) +
                  "\nUser presets: " + juce::String (user) + " / " + juce::String (PresetManager::kMaxUserPresets) +
                  "\n\nDouble-click to load. Click the star to mark a favourite.\nMIDI Program Change selects factory presets (CC0 = bank).",
                  juce::dontSendNotification);
}

// ============================================================================ header
Header::Header (Ctx& c, std::function<void (int)> onTab, std::function<void (float)> onZoom)
    : ctx (c), tabChanged (std::move (onTab)), zoomChanged (std::move (onZoom)), masterVol (c, MasterVol, "Master", Knob::Mini), meter (c), midi (c)
{
    for (auto* b : { &prev, &next, &presetName, &save, &userBank }) addAndMakeVisible (b);
    prev.onClick = [this] { if (ctx.proc.presets->next (-1)) ctx.proc.uiPresetChangedCounter.fetch_add (1); };
    next.onClick = [this] { if (ctx.proc.presets->next (1)) ctx.proc.uiPresetChangedCounter.fetch_add (1); };
    presetName.onClick = [this] { showPresetMenu(); };
    save.onClick = [this] { savePresetDialog(); };
    userBank.onClick = [this] { tabChanged (5); };
    save.setTooltip ("Save the current sound as a user preset");
    userBank.setTooltip ("Open the user bank in the preset browser");
    const char* names[6] = { "Main", "Sources", "Modulation", "Effects", "Sequencer", "Presets" };
    for (int t = 0; t < 6; ++t)
    {
        tabs[t].setButtonText (names[t]);
        tabs[t].getProperties().set ("flat", true);
        tabs[t].setClickingTogglesState (false);
        tabs[t].onClick = [this, t] { tabChanged (t); };
        addAndMakeVisible (tabs[t]);
    }
    addAndMakeVisible (masterVol);
    addAndMakeVisible (meter);
    addAndMakeVisible (midi);
    addAndMakeVisible (zoom);
    for (int z : { 50, 75, 100, 125, 150 }) zoom.addItem (juce::String (z) + "%", z);
    zoom.setSelectedId ((int) std::lround (ctx.proc.getUiScale() * 100.0f) / 25 * 25, juce::dontSendNotification);
    zoom.onChange = [this] { zoomChanged ((float) zoom.getSelectedId() / 100.0f); };
    zoom.setTooltip ("Interface size");
    setTab (0);
}

void Header::setTab (int t)
{
    for (int i = 0; i < 6; ++i) tabs[i].setToggleState (i == t, juce::dontSendNotification);
}

void Header::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient grad (juce::Colour (0xff141416), 0, 0, juce::Colour (0xff0f0f10), 0, r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRect (r);
    g.setColour (juce::Colours::black);
    g.drawHorizontalLine (getHeight() - 1, 0, r.getRight());
    // logo mark: two interlocking vowel loops
    const auto c = juce::Point<float> (30, r.getCentreY());
    g.setColour (colours::text);
    g.drawEllipse (c.x - 13, c.y - 8, 16, 16, 2.0f);
    g.drawEllipse (c.x - 3, c.y - 8, 16, 16, 2.0f);
    g.setColour (colours::accent);
    g.fillEllipse (c.x + 3.5f, c.y - 2.5f, 5, 5);
    g.setColour (colours::textDim);
    g.setFont (Fonts::regular (10.0f));
    const double bpm = ctx.proc.getHostBpm();
    g.drawText (juce::String (bpm, 1) + " BPM" + (ctx.proc.isHostPlaying() ? "  >" : ""), juce::Rectangle<float> (560, 0, 90, r.getHeight()), juce::Justification::centredLeft);
}

void Header::resized()
{
    auto r = getLocalBounds().reduced (8, 10);
    r.removeFromLeft (46);
    auto pb = r.removeFromLeft (300);
    prev.setBounds (pb.removeFromLeft (28));
    next.setBounds (pb.removeFromRight (28));
    presetName.setBounds (pb.reduced (3, 0));
    r.removeFromLeft (6);
    save.setBounds (r.removeFromLeft (52));
    r.removeFromLeft (4);
    userBank.setBounds (r.removeFromLeft (52));
    r.removeFromLeft (8);
    midi.setBounds (r.removeFromLeft (74));
    r.removeFromLeft (96);
    zoom.setBounds (r.removeFromRight (70).reduced (0, 2));
    r.removeFromRight (8);
    meter.setBounds (r.removeFromRight (90).reduced (0, 6));
    r.removeFromRight (4);
    masterVol.setBounds (r.removeFromRight (64).withY (0).withHeight (getHeight()));
    r.removeFromRight (8);
    const int tw = r.getWidth() / 6;
    for (int t = 0; t < 6; ++t) tabs[t].setBounds (r.getX() + t * tw, 0, tw, getHeight());
}

void Header::tick()
{
    meter.tick();
    midi.tick();
    const int c = ctx.proc.uiPresetChangedCounter.load();
    const juce::String name = ctx.proc.presets->currentName() + (ctx.proc.presets->isDirty() ? " *" : "");
    if (c != lastCounter || presetName.getButtonText() != name) { lastCounter = c; presetName.setButtonText (name); }
    repaint (juce::Rectangle<int> (560, 0, 90, getHeight()));
}

void Header::showPresetMenu()
{
    auto& pm = *ctx.proc.presets;
    juce::PopupMenu menu;
    menu.addItem (1, "Init Patch");
    menu.addSeparator();
    const auto& all = pm.all();
    for (auto* cat : factoryCategories)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < all.size(); ++i)
            if (all[i].factory && all[i].category == cat) sub.addItem (1000 + i, all[i].name, true, i == pm.currentIndex());
        menu.addSubMenu (cat, sub);
    }
    juce::PopupMenu user;
    for (int i = 0; i < all.size(); ++i) if (! all[i].factory) user.addItem (1000 + i, all[i].name, true, i == pm.currentIndex());
    menu.addSubMenu ("User", user, user.getNumItems() > 0);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetName), [this] (int r)
    {
        if (r == 1) ctx.proc.presets->loadInit();
        else if (r >= 1000) ctx.proc.presets->load (r - 1000);
        if (r > 0) ctx.proc.uiPresetChangedCounter.fetch_add (1);
    });
}

void Header::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("Save preset", "Save the current sound to the user bank.", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", ctx.proc.presets->currentName(), "Name");
    juce::StringArray cats { "User" };
    for (auto* c : factoryCategories) cats.add (c);
    w->addComboBox ("category", cats, "Category");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
    {
        if (r != 1) return;
        const auto name = w->getTextEditorContents ("name");
        const auto cat = w->getComboBoxComponent ("category")->getText();
        auto err = ctx.proc.presets->saveUser (name, cat, false);
        if (err == "exists")
        {
            juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Overwrite?", "A user preset called \"" + name + "\" exists. Overwrite it?",
                                                "Overwrite", "Cancel", this, juce::ModalCallbackFunction::create ([this, name, cat] (int rr)
                                                {
                                                    if (rr) { ctx.proc.presets->saveUser (name, cat, true); ctx.proc.uiPresetChangedCounter.fetch_add (1); }
                                                }));
            return;
        }
        if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "VOXERA", err, "OK", this);
        ctx.proc.uiPresetChangedCounter.fetch_add (1);
    }), true);
}
} // namespace vox::ui
