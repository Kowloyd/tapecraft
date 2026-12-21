#include "Panels.h"
#include <map>

namespace tc
{
using namespace juce;

// Advanced-view tab indices (must match AdvancedView)
enum AdvTab { TabClassic = 0, TabExperimental, TabCinema, TabLayers, TabMixer, TabReverb, TabDelay, TabModulation,
              TabSpatial, TabSaturation, TabEQ, TabModMatrix, TabMorph, TabSettings };

// ------------------------------------------------------------------------------------------
SectionPanel::SectionPanel (UiContext& c, String t, int onParam, int advancedTab) : ctx (c), title (std::move (t))
{
    if (onParam >= 0)
    {
        onButton = std::make_unique<HardwareButton> (ctx, onParam, "ON");
        addAndMakeVisible (*onButton);
    }
    if (advancedTab >= 0)
    {
        advButton = std::make_unique<TextButton> ("ADV");
        advButton->setTooltip ("Open detailed parameters in the Advanced View");
        advButton->onClick = [this, advancedTab] { if (ctx.openAdvanced) ctx.openAdvanced (advancedTab); };
        addAndMakeVisible (*advButton);
    }
}

void SectionPanel::collectAnimated (Array<Animated*>& list)
{
    list.addArray (animated);
    if (auto* a = dynamic_cast<Animated*> (this)) list.addIfNotAlreadyThere (a);
}

void SectionPanel::resized()
{
    if (onButton) onButton->setBounds (getWidth() - 92, 8, 80, 26);
    if (advButton) advButton->setBounds (getWidth() - (onButton ? 142 : 60), 9, 44, 24);
}

void SectionPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawMetalPanel (g, r, 5.f);
    auto bar = r.removeFromTop ((float) titleHeight).reduced (8.f, 6.f);
    TapecraftLookAndFeel::drawMetalPanel (g, bar, 3.f, false);
    g.setColour (theme::cream);
    g.setFont (theme::font (19.f).withHorizontalScale (0.95f));
    g.drawText (title, bar.reduced (14.f, 0), Justification::centredLeft, false);
    const float s = 4.f;
    for (auto p : { Point<float> (7.f, 7.f), Point<float> ((float) getWidth() - 7.f, 7.f),
                    Point<float> (7.f, (float) getHeight() - 7.f), Point<float> ((float) getWidth() - 7.f, (float) getHeight() - 7.f) })
        TapecraftLookAndFeel::drawScrew (g, p, s);
}

static void layoutKnobRows (const std::vector<Component*>& items, Rectangle<int> area, int columns)
{
    const int rows = ((int) items.size() + columns - 1) / columns;
    const int rh = area.getHeight() / jmax (1, rows);
    const int cw = area.getWidth() / columns;
    for (size_t i = 0; i < items.size(); ++i)
    {
        const int row = (int) i / columns, col = (int) i % columns;
        items[i]->setBounds (area.getX() + col * cw, area.getY() + row * rh, cw, rh);
    }
}

// ------------------------------------------------------------------------------------------
ClassicPanel::ClassicPanel (UiContext& c) : SectionPanel (c, String (CharPointer_UTF8 ("ENGINE 1 \xe2\x80\x94 CLASSIC")), CL_ON, TabClassic)
{
    machine = &make<ParamCombo> (ctx, CL_MACHINE);
    tape = &make<ParamCombo> (ctx, CL_TAPE);
    speed = &make<SegmentedChoice> (ctx, CL_SPEED, StringArray { "7.5", "15", "30" });
    auto& meters = ctx.proc.getShared().engineMeters[0];
    vu = &make<VUMeter> ([&meters] { return 0.5f * (meters.rmsL.load() + meters.rmsR.load()); }, "VU");

    const int ids[] = { CL_INPUT, CL_DRIVE, CL_BIAS, CL_SAT, CL_OUTPUT, CL_HFROLL, CL_LFBUMP, CL_HYST, CL_AGE, CL_MIX };
    const char* names[] = { "Input", "Drive", "Bias", "Saturation", "Output", "HF Roll", "LF Bump", "Hysteresis", "Age", "Mix" };
    for (int i = 0; i < 10; ++i) knobs.push_back (&make<Knob> (ctx, ids[i], names[i], Knob::Medium));
}

void ClassicPanel::resized()
{
    SectionPanel::resized();
    auto c = content();
    auto top = c.removeFromTop (146).withTrimmedTop (4);
    auto left = top.removeFromLeft (214).reduced (8, 6);
    machine->setBounds (left.getX(), left.getY() + 18, left.getWidth(), 26);
    tape->setBounds (left.getX(), left.getY() + 66, left.getWidth(), 26);
    speed->setBounds (left.getX() + 58, left.getY() + 102, left.getWidth() - 58, 26);
    vu->setBounds (top.withTrimmedLeft (10));
    std::vector<Component*> k (knobs.begin(), knobs.end());
    layoutKnobRows (k, c.withTrimmedTop (6), 5);
}

void ClassicPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content();
    auto box = c.removeFromTop (146).withTrimmedTop (4).removeFromLeft (214).toFloat();
    TapecraftLookAndFeel::drawMetalPanel (g, box, 4.f, false);
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (13.f, false));
    auto l = box.reduced (8.f, 6.f);
    g.drawText ("Machine", l.withHeight (16.f), Justification::centredLeft, false);
    g.drawText ("Tape", l.withY (l.getY() + 48.f).withHeight (16.f), Justification::centredLeft, false);
    g.drawText ("Speed  IPS", l.withY (l.getY() + 102.f).withHeight (26.f), Justification::centredLeft, false);
}

// ------------------------------------------------------------------------------------------
namespace
{
// A knob-row cell that hosts a switch (e.g. Reverse) with a label and OFF/ON legend.
class SwitchCell : public Component
{
public:
    SwitchCell (UiContext& c, int param, String lbl) : button (c, param, {}), label (std::move (lbl)) { addAndMakeVisible (button); }
    void resized() override { button.setBounds (getLocalBounds().withSizeKeepingCentre (40, 28).translated (0, 4)); }
    void paint (Graphics& g) override
    {
        g.setColour (theme::cream);
        g.setFont (theme::condensed (13.5f));
        g.drawText (label, getLocalBounds().removeFromTop (16), Justification::centred, false);
        g.setColour (theme::creamDim);
        g.setFont (theme::condensed (10.f, false));
        auto b = button.getBounds();
        g.drawText ("OFF", b.getX() - 26, b.getY(), 24, b.getHeight(), Justification::centredRight, false);
        g.drawText ("ON", b.getRight() + 2, b.getY(), 24, b.getHeight(), Justification::centredLeft, false);
    }
    LedButton button;
private:
    String label;
};
} // namespace

ExperimentalPanel::ExperimentalPanel (UiContext& c) : SectionPanel (c, String (CharPointer_UTF8 ("ENGINE 2 \xe2\x80\x94 EXPERIMENTAL")), EX_ON, TabExperimental)
{
    mode = &make<ModeSelector> (ctx, EX_MODE);
    wave = &make<WaveDisplay> (ctx.proc.getShared());
    displays.push_back (&make<ValueDisplay> (ctx, EX_GSIZE, "Grain Size"));
    displays.push_back (&make<ValueDisplay> (ctx, EX_GDENS, "Density"));
    displays.push_back (&make<ValueDisplay> (ctx, EX_GSCAT, "Scatter"));

    cells.push_back (&make<Knob> (ctx, EX_GPOS, "Position"));
    auto& sw = make<SwitchCell> (ctx, EX_REVERSE, "Reverse");
    reverse = &sw.button;
    cells.push_back (&sw);
    cells.push_back (&make<Knob> (ctx, EX_FREEZE, "Freeze"));
    cells.push_back (&make<Knob> (ctx, EX_PITCH, "Pitch"));
    cells.push_back (&make<Knob> (ctx, EX_OUTPUT, "Output"));
    cells.push_back (&make<Knob> (ctx, EX_FEEDBACK, "Feedback"));
    cells.push_back (&make<Knob> (ctx, EX_RANDOM, "Random"));
    cells.push_back (&make<Knob> (ctx, EX_TEXTURE, "Texture"));
    cells.push_back (&make<Knob> (ctx, EX_SPMIX, "Spectral"));
    cells.push_back (&make<Knob> (ctx, EX_MIX, "Mix"));
}

void ExperimentalPanel::resized()
{
    SectionPanel::resized();
    auto c = content();
    auto top = c.removeFromTop (146).withTrimmedTop (4);
    auto modeBox = top.removeFromLeft (104).reduced (6, 6);
    mode->setBounds (modeBox.withTrimmedTop (20));
    auto disp = top.removeFromRight (118);
    wave->setBounds (top.reduced (6, 0));
    for (int i = 0; i < 3; ++i) displays[(size_t) i]->setBounds (disp.getX(), disp.getY() + i * 47, disp.getWidth(), 44);
    layoutKnobRows (cells, c.withTrimmedTop (6), 5);
}

void ExperimentalPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content();
    auto box = c.removeFromTop (146).withTrimmedTop (4).removeFromLeft (104).toFloat();
    TapecraftLookAndFeel::drawMetalPanel (g, box, 4.f, false);
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (13.f, false));
    g.drawText ("Mode", box.reduced (8.f, 6.f).withHeight (16.f), Justification::centredLeft, false);
}

// ------------------------------------------------------------------------------------------
CinemaPanel::CinemaPanel (UiContext& c) : SectionPanel (c, String (CharPointer_UTF8 ("ENGINE 3 \xe2\x80\x94 CINEMA")), CI_ON, TabCinema)
{
    mode = &make<ModeSelector> (ctx, CI_MODE);
    spectrum = &make<SpectrumDisplay> (ctx.proc.getShared());
    displays.push_back (&make<ValueDisplay> (ctx, CI_SIZE, "Size"));
    displays.push_back (&make<ValueDisplay> (ctx, CI_EVRATE, "Evolve"));
    displays.push_back (&make<ValueDisplay> (ctx, CI_MOTION, "Motion"));

    const int ids[] = { CI_SPACE, CI_TEXTURE, CI_EVOL, CI_DIFFUSE, CI_OUTPUT, CI_FIELD, CI_DEPTH, CI_MOD, CI_DECAY, CI_MIX };
    const char* names[] = { "Space", "Texture", "Evolution", "Diffuse", "Output", "Width", "Depth", "Mod", "Decay", "Mix" };
    for (int i = 0; i < 10; ++i) knobs.push_back (&make<Knob> (ctx, ids[i], names[i]));
}

void CinemaPanel::resized()
{
    SectionPanel::resized();
    auto c = content();
    auto top = c.removeFromTop (146).withTrimmedTop (4);
    auto modeBox = top.removeFromLeft (110).reduced (6, 6);
    mode->setBounds (modeBox.withTrimmedTop (20));
    auto disp = top.removeFromRight (106);
    spectrum->setBounds (top.reduced (6, 0));
    for (int i = 0; i < 3; ++i) displays[(size_t) i]->setBounds (disp.getX(), disp.getY() + i * 47, disp.getWidth(), 44);
    std::vector<Component*> k (knobs.begin(), knobs.end());
    layoutKnobRows (k, c.withTrimmedTop (6), 5);
}

void CinemaPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content();
    auto box = c.removeFromTop (146).withTrimmedTop (4).removeFromLeft (110).toFloat();
    TapecraftLookAndFeel::drawMetalPanel (g, box, 4.f, false);
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (13.f, false));
    g.drawText ("Mode", box.reduced (8.f, 6.f).withHeight (16.f), Justification::centredLeft, false);
}

// ------------------------------------------------------------------------------------------
MixerPanel::MixerPanel (UiContext& c) : SectionPanel (c, "ENGINE MIXER", -1, TabMixer)
{
    auto& sh = ctx.proc.getShared();
    for (int e = 0; e < 3; ++e)
    {
        const auto& ids = engineParams (e);
        auto& s = strips[e];
        s.fader = &make<Fader> (ctx, ids.level);
        s.meter = &make<BarMeter> (sh.engineMeters[e]);
        s.pan = &make<Knob> (ctx, ids.pan, "Pan", Knob::Small);
        s.pan->setRangeLabels ("L", "R");
        s.width = &make<Knob> (ctx, ids.width, "Width", Knob::Small);
        s.solo = &make<HardwareButton> (ctx, ids.solo, "S", false);
        s.mute = &make<HardwareButton> (ctx, ids.mute, "M", false);
        s.level = &make<ValueDisplay> (ctx, ids.level, String());
    }
    unity = &make<LedButton> (ctx, MIX_UNITY, "UNITY SUM");
}

void MixerPanel::resized()
{
    SectionPanel::resized();
    unity->setBounds (getWidth() - 175, 10, 110, 22);
    auto c = content();
    const int sw = c.getWidth() / 3;
    for (int e = 0; e < 3; ++e)
    {
        auto s = Rectangle<int> (c.getX() + e * sw, c.getY() + 18, sw, c.getHeight() - 18);
        auto& st = strips[e];
        st.fader->setBounds (s.getX() + 8, s.getY(), 40, s.getHeight() - 30);
        st.meter->setBounds (s.getX() + 50, s.getY() + 6, 12, s.getHeight() - 42);
        st.level->setBounds (s.getX() + 4, s.getBottom() - 26, 60, 24);
        st.pan->setBounds (s.getX() + 66, s.getY() - 4, sw - 70, 64);
        st.width->setBounds (s.getX() + 66, s.getY() + 60, sw - 70, 60);
        st.solo->setBounds (s.getX() + 74, s.getBottom() - 30, 36, 26);
        st.mute->setBounds (s.getX() + 116, s.getBottom() - 30, 36, 26);
    }
}

void MixerPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content();
    const int sw = c.getWidth() / 3;
    const char* names[] = { "CLASSIC", "EXPERIMENTAL", "CINEMA" };
    for (int e = 0; e < 3; ++e)
    {
        auto s = Rectangle<int> (c.getX() + e * sw, c.getY(), sw, c.getHeight()).toFloat();
        if (e > 0) { g.setColour (Colours::black.withAlpha (0.5f)); g.drawVerticalLine ((int) s.getX(), s.getY(), s.getBottom()); }
        g.setColour (theme::amber);
        g.setFont (theme::condensed (15.f));
        g.drawText (names[e], s.withHeight (18.f), Justification::centred, false);
    }
}

// ------------------------------------------------------------------------------------------
SendMatrixPanel::SendMatrixPanel (UiContext& c) : SectionPanel (c, "SEND MATRIX", -1, TabMixer)
{
    for (int e = 0; e < 3; ++e)
    {
        const auto& ids = engineParams (e);
        for (int id : { ids.sndRev, ids.sndDly, ids.sndMod, ids.sndSpc, ids.sndMaster })
            knobs.push_back (&make<Knob> (ctx, id, String(), Knob::Tiny));
        pre.push_back (&make<LedButton> (ctx, ids.sndPre, String(), theme::petrol.brighter (0.6f)));
        on.push_back (&make<LedButton> (ctx, ids.sndOn, String(), theme::green));
    }
}

void SendMatrixPanel::resized()
{
    SectionPanel::resized();
    auto c = content();
    const int labelW = 92, colW = 34, rowH = (c.getHeight() - 18) / 3;
    for (int e = 0; e < 3; ++e)
    {
        const int y = c.getY() + 18 + e * rowH;
        for (int k = 0; k < 5; ++k)
            knobs[(size_t) (e * 5 + k)]->setBounds (c.getX() + labelW + k * colW, y + (rowH - colW) / 2, colW, colW);
        pre[(size_t) e]->setBounds (c.getX() + labelW + 5 * colW + 4, y + (rowH - 22) / 2, 26, 22);
        on[(size_t) e]->setBounds (c.getX() + labelW + 6 * colW + 2, y + (rowH - 22) / 2, 26, 22);
    }
}

void SendMatrixPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content();
    const int labelW = 92, colW = 34, rowH = (c.getHeight() - 18) / 3;
    const char* cols[] = { "REV", "DLY", "MOD", "SPC", "MST", "PRE", "ON" };
    g.setFont (theme::condensed (12.5f));
    g.setColour (theme::cream);
    for (int k = 0; k < 7; ++k)
        g.drawText (cols[k], c.getX() + labelW + k * colW - 2, c.getY(), colW + 4, 16, Justification::centred, false);
    const char* rows[] = { "CLASSIC", "EXPERIMENTAL", "CINEMA" };
    for (int e = 0; e < 3; ++e)
    {
        auto rr = Rectangle<int> (c.getX(), c.getY() + 18 + e * rowH, labelW - 6, rowH).reduced (0, 4).toFloat();
        TapecraftLookAndFeel::drawMetalPanel (g, rr, 3.f, false);
        g.setColour (theme::cream);
        g.setFont (theme::condensed (12.f).withHorizontalScale (0.8f));
        g.drawFittedText (rows[e], rr.reduced (6.f, 0).toNearestInt(), Justification::centredLeft, 1, 0.7f);
    }
}

// ------------------------------------------------------------------------------------------
RoutingPanel::RoutingPanel (UiContext& c) : SectionPanel (c, "ROUTING", -1, TabMixer)
{
    mode = &make<ModeSelector> (ctx, ROUTING_MODE);
    diagram = &make<RoutingDiagram> (ctx);
    order = &make<ParamCombo> (ctx, SERIAL_ORDER);
    hybrid = &make<ParamCombo> (ctx, HYBRID_TOPO);
}

void RoutingPanel::resized()
{
    SectionPanel::resized();
    auto c = content();
    auto bottom = c.removeFromBottom (30);
    mode->setBounds (c.removeFromLeft (84).reduced (0, 18));
    diagram->setBounds (c);
    order->setBounds (bottom.reduced (0, 2));
    hybrid->setBounds (bottom.reduced (0, 2));
}

void RoutingPanel::tick (float)
{
    const int m = (int) std::lround (ctx.proc.getBridge().raw (ROUTING_MODE));
    order->setVisible (m == 1);
    hybrid->setVisible (m == 2);
}

// ------------------------------------------------------------------------------------------
ReelsPanel::ReelsPanel (UiContext& c) : ctx (c), reels (c) { addAndMakeVisible (reels); }

void ReelsPanel::resized() { reels.setBounds (getLocalBounds().reduced (6).withTrimmedBottom (18)); }

void ReelsPanel::tick (float dt)
{
    reels.tick (dt);
    repaint (getLocalBounds().removeFromBottom (20));
}

void ReelsPanel::paint (Graphics& g)
{
    auto& sh = ctx.proc.getShared();
    const double sr = ctx.proc.getSampleRate() > 0 ? ctx.proc.getSampleRate() : 48000.0;
    const float latMs = (float) (sh.latencySamples.load() * 1000.0 / sr);
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (11.5f, false));
    g.drawText ("LATENCY " + String (latMs, 1) + " ms   CPU " + String (roundToInt (sh.cpuLoad.load() * 100.f)) + " %",
                getLocalBounds().removeFromBottom (18), Justification::centred, false);
}

// ------------------------------------------------------------------------------------------
MasterEffectsPanel::MasterEffectsPanel (UiContext& c) : SectionPanel (c, "MASTER EFFECTS")
{
    struct Def { const char* name; int on; int selector; std::vector<std::pair<int, const char*>> knobs; int tab; bool valueSelector; };
    const std::vector<Def> defs = {
        { "REVERB",     REV_ON, REV_MODE, { { REV_TIME, "Time" }, { REV_MIX, "Mix" } }, TabReverb, false },
        { "DELAY",      DLY_ON, DLY_MODE, { { DLY_TIME, "Time" }, { DLY_FB, "Feedback" } }, TabDelay, false },
        { "MODULATION", MOD_ON, MOD_MODE, { { MOD_RATE, "Rate" }, { MOD_DEPTH, "Depth" } }, TabModulation, false },
        { "SPATIAL",    SPC_ON, SPC_MODE, { { SPC_WIDTH, "Width" }, { SPC_DEPTH, "Depth" } }, TabSpatial, false },
        { "SATURATION", SAT_ON, SAT_MODE, { { SAT_DRIVE, "Drive" }, { SAT_TONE, "Tone" } }, TabSaturation, false },
        { "MASTER EQ",  EQ_ON,  EQ_TILT,  { { EQ_LOWGAIN, "Low" }, { EQ_LMGAIN, "Mid" }, { EQ_HIGAIN, "High" } }, TabEQ, true },
    };
    for (const auto& d : defs)
    {
        Module m;
        m.name = d.name;
        m.on = &make<LedButton> (ctx, d.on, d.name);
        if (d.valueSelector) m.selector = &make<ValueDisplay> (ctx, d.selector, String());
        else m.selector = &make<ParamCombo> (ctx, d.selector);
        for (const auto& k : d.knobs)
        {
            auto& knob = make<Knob> (ctx, k.first, k.second, d.knobs.size() > 2 ? Knob::Small : Knob::Medium);
            knob.setRangeLabels ({}, {});      // compact modules: value shown in the drag bubble
            m.knobs.push_back (&knob);
        }
        m.more = &make<TextButton> (String (CharPointer_UTF8 ("\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2")));
        m.more->setTooltip ("All parameters of this effect");
        const int tab = d.tab;
        m.more->onClick = [this, tab] { if (ctx.openAdvanced) ctx.openAdvanced (tab); };
        modules.push_back (std::move (m));
    }
}

void MasterEffectsPanel::resized()
{
    SectionPanel::resized();
    auto c = content().withTrimmedTop (4);
    const int w = c.getWidth() / (int) modules.size();
    for (size_t i = 0; i < modules.size(); ++i)
    {
        auto r = Rectangle<int> (c.getX() + (int) i * w, c.getY(), w, c.getHeight()).reduced (4, 0);
        auto& m = modules[i];
        auto head = r.removeFromTop (30).reduced (6, 4);
        m.more->setBounds (head.removeFromRight (30));
        m.on->setBounds (head);
        m.selector->setBounds (r.removeFromTop (34).reduced (8, 4));
        std::vector<Component*> k (m.knobs.begin(), m.knobs.end());
        layoutKnobRows (k, r.reduced (2, 6), (int) m.knobs.size());
    }
}

void MasterEffectsPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content().withTrimmedTop (4);
    const int w = c.getWidth() / (int) modules.size();
    for (size_t i = 0; i < modules.size(); ++i)
        TapecraftLookAndFeel::drawMetalPanel (g, Rectangle<int> (c.getX() + (int) i * w, c.getY(), w, c.getHeight()).reduced (4, 0).toFloat(), 4.f, false);
}

// ------------------------------------------------------------------------------------------
MasterOutPanel::MasterOutPanel (UiContext& c) : SectionPanel (c, "MASTER OUT", -1, TabSettings)
{
    auto& m = ctx.proc.getShared().master;
    vuL = &make<VUMeter> ([&m] { return m.rmsL.load(); }, "L");
    vuR = &make<VUMeter> ([&m] { return m.rmsR.load(); }, "R");
    volume = &make<Knob> (ctx, MASTER_VOL, "Volume", Knob::Medium, true);
    limiter = &make<LedButton> (ctx, LIMITER_ON, "Limiter");
    mono = &make<LedButton> (ctx, MONO_MON, "Mono", theme::petrol.brighter (0.6f));
    bypass = &make<LedButton> (ctx, GLOBAL_BYPASS, "Bypass", theme::red);
}

void MasterOutPanel::resized()
{
    SectionPanel::resized();
    auto c = content();
    auto top = c.removeFromTop (114).withTrimmedTop (4);
    vuL->setBounds (top.removeFromLeft (124));
    top.removeFromLeft (6);
    vuR->setBounds (top.removeFromLeft (124));
    volume->setBounds (top.withTrimmedLeft (4));
    auto bottom = c.withTrimmedTop (8);
    auto leds = bottom.removeFromLeft (100);
    limiter->setBounds (leds.removeFromTop (24));
    mono->setBounds (leds.removeFromTop (24));
    bypass->setBounds (leds.removeFromTop (24));
    clipArea = bottom.removeFromRight (64).removeFromTop (24);
}

void MasterOutPanel::tick (float dt)
{
    auto& sh = ctx.proc.getShared();
    peakL = jmax (sh.master.peakL.exchange (0.f), peakL * std::exp (-dt * 4.f));
    peakR = jmax (sh.master.peakR.exchange (0.f), peakR * std::exp (-dt * 4.f));
    holdL = jmax (Decibels::gainToDecibels (peakL, -60.f), holdL - dt * 6.f);
    holdR = jmax (Decibels::gainToDecibels (peakR, -60.f), holdR - dt * 6.f);
    gr = sh.limiterGainReductionDb.load();
    corr = sh.correlation.load();
    clip = clip || sh.clip.exchange (false);
    repaint (getLocalBounds().withTrimmedTop (150));
}

void MasterOutPanel::mouseDown (const MouseEvent& e)
{
    if (clipArea.contains (e.getPosition())) { clip = false; repaint(); }
}

void MasterOutPanel::paint (Graphics& g)
{
    SectionPanel::paint (g);
    auto c = content();
    c.removeFromTop (122);
    auto info = c.withTrimmedLeft (106).toFloat();
    g.setFont (theme::condensed (12.f, false));
    g.setColour (theme::creamDim);
    auto row = [&] (const String& k, const String& v, float y)
    {
        g.setColour (theme::creamDim);
        g.drawText (k, info.getX(), y, 60.f, 16.f, Justification::centredLeft, false);
        g.setColour (theme::cream);
        g.drawText (v, info.getX() + 60.f, y, 90.f, 16.f, Justification::centredLeft, false);
    };
    auto fmt = [] (float db) { return db <= -59.f ? String ("-inf") : String (db, 1); };
    row ("PEAK L", fmt (holdL) + " dB", info.getY());
    row ("PEAK R", fmt (holdR) + " dB", info.getY() + 18.f);
    row ("GR", String (-gr, 1) + " dB", info.getY() + 36.f);

    // correlation bar
    auto bar = Rectangle<float> (info.getX(), info.getY() + 58.f, 150.f, 8.f);
    TapecraftLookAndFeel::drawInset (g, bar, 2.f);
    const float x = bar.getCentreX() + corr * bar.getWidth() * 0.5f;
    g.setColour (corr < 0.f ? theme::red : theme::green);
    g.fillRect (Rectangle<float> (jmin (x, bar.getCentreX()), bar.getY() + 1.f, std::abs (x - bar.getCentreX()), bar.getHeight() - 2.f));
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (10.f, false));
    g.drawText ("-1     PHASE     +1", bar.translated (0, 9.f).withHeight (12.f), Justification::centred, false);

    // clip indicator (click to reset)
    TapecraftLookAndFeel::drawLed (g, clipArea.toFloat().removeFromLeft (14.f).withSizeKeepingCentre (12.f, 12.f), clip, theme::red);
    g.setColour (clip ? theme::red : theme::creamDim);
    g.setFont (theme::condensed (12.f));
    g.drawText ("CLIP", clipArea.toFloat().withTrimmedLeft (20.f), Justification::centredLeft, false);
}

// ------------------------------------------------------------------------------------------
HeaderBar::HeaderBar (UiContext& c, std::function<void()> openBrowser, std::function<void()> toggleAdvanced)
    : ctx (c),
      engClassic (c, CL_ON, "CLASSIC"), engExp (c, EX_ON, "EXPERIMENTAL"), engCinema (c, CI_ON, "CINEMA"),
      onBrowse (std::move (openBrowser)), onAdvanced (std::move (toggleAdvanced))
{
    for (auto* b : { &engClassic, &engExp, &engCinema }) addAndMakeVisible (*b);
    for (auto* b : { &abA, &abB, &randomBtn, &prev, &next, &save, &browse, &advanced }) addAndMakeVisible (*b);
    abA.setClickingTogglesState (false);
    abB.setClickingTogglesState (false);
    abA.setTooltip ("A/B comparison: state A");
    abB.setTooltip ("A/B comparison: state B");
    abA.onClick = [this] { ctx.proc.getSession().selectSlot (0); };
    abB.onClick = [this] { ctx.proc.getSession().selectSlot (1); };
    randomBtn.setTooltip ("Randomize / Mutate / Undo");
    randomBtn.onClick = [this] { showRandomMenu(); };
    prev.onClick = [this] { ctx.proc.getPresets().previous(); };
    next.onClick = [this] { ctx.proc.getPresets().next(); };
    save.setTooltip ("Save preset");
    save.onClick = [this] { showSaveDialog(); };
    browse.setTooltip ("Preset browser");
    browse.onClick = [this] { if (onBrowse) onBrowse(); };
    advanced.setTooltip ("Advanced View");
    advanced.onClick = [this] { if (onAdvanced) onAdvanced(); };
    ctx.proc.getPresets().addChangeListener (this);
}

HeaderBar::~HeaderBar() { ctx.proc.getPresets().removeChangeListener (this); }

void HeaderBar::tick (float)
{
    const int slot = ctx.proc.getSession().activeSlot();
    abA.setToggleState (slot == 0, dontSendNotification);
    abB.setToggleState (slot == 1, dontSendNotification);
}

void HeaderBar::resized()
{
    engClassic.setBounds (470, 12, 112, 36);
    engExp.setBounds (588, 12, 150, 36);
    engCinema.setBounds (744, 12, 112, 36);
    abA.setBounds (870, 14, 30, 32);
    abB.setBounds (902, 14, 30, 32);
    randomBtn.setBounds (940, 14, 48, 32);
    advanced.setBounds (994, 14, 46, 32);
    presetArea = { 1104, 14, 120, 32 };
    presetArea.setRight (getWidth() - 140);
    prev.setBounds (presetArea.getRight() + 4, 14, 24, 32);
    next.setBounds (presetArea.getRight() + 30, 14, 24, 32);
    save.setBounds (presetArea.getRight() + 58, 14, 44, 32);
    browse.setBounds (presetArea.getRight() + 106, 14, 30, 32);
}

void HeaderBar::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawMetalPanel (g, r, 5.f);

    // embossed logo
    auto logo = Rectangle<float> (26.f, 6.f, 330.f, r.getHeight() - 12.f);
    g.setFont (theme::font (44.f).withHorizontalScale (1.02f).withExtraKerningFactor (0.08f));
    g.setColour (Colours::black.withAlpha (0.7f));
    g.drawText ("TAPECRAFT", logo.translated (1.5f, 2.f), Justification::centredLeft, false);
    ColourGradient grad (Colour (0xffd9d3c3), 0, logo.getY(), Colour (0xff8a8578), 0, logo.getBottom(), false);
    g.setGradientFill (grad);
    g.drawText ("TAPECRAFT", logo, Justification::centredLeft, false);

    g.setColour (theme::cream);
    g.setFont (theme::condensed (13.f));
    g.drawText ("MULTI-ENGINE", 345, 12, 120, 18, Justification::centredLeft, false);
    g.drawText ("TAPE PROCESSOR", 345, 30, 120, 18, Justification::centredLeft, false);

    // preset section
    g.setColour (theme::cream);
    g.setFont (theme::condensed (14.f));
    g.drawText ("PRESET", (float) presetArea.getX() - 62.f, (float) presetArea.getY(), 58.f, (float) presetArea.getHeight(), Justification::centredRight, false);
    TapecraftLookAndFeel::drawInset (g, presetArea.toFloat(), 3.f);
    g.setColour (theme::amber);
    g.setFont (theme::condensed (15.f, false));
    g.drawText (ctx.proc.getPresets().currentName(), presetArea.toFloat().reduced (10.f, 0), Justification::centredLeft, true);
    Path arrow;
    const float ax = (float) presetArea.getRight() - 14.f, ay = (float) presetArea.getCentreY();
    arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (theme::creamDim);
    g.fillPath (arrow);

    for (auto p : { Point<float> (10.f, 10.f), Point<float> (r.getWidth() - 10.f, 10.f), Point<float> (10.f, r.getHeight() - 10.f), Point<float> (r.getWidth() - 10.f, r.getHeight() - 10.f) })
        TapecraftLookAndFeel::drawScrew (g, p, 4.f);
}

void HeaderBar::mouseUp (const MouseEvent& e)
{
    if (presetArea.contains (e.getPosition())) showPresetMenu();
}

void HeaderBar::showPresetMenu()
{
    auto& pm = ctx.proc.getPresets();
    PopupMenu root;
    std::map<String, PopupMenu> cats;
    const auto& list = pm.entries();
    for (int i = 0; i < list.size(); ++i)
    {
        const auto& e = list.getReference (i);
        const String top = e.category.upToFirstOccurrenceOf ("/", false, false);
        cats[top].addItem (i + 1, (pm.isFavorite (e) ? String (CharPointer_UTF8 ("\xe2\x98\x85 ")) : String()) + e.name
                                      + "  (" + e.category.fromFirstOccurrenceOf ("/", false, false) + ")",
                           true, pm.currentIndex() == i);
    }
    for (auto& kv : cats) root.addSubMenu (kv.first, kv.second);
    root.addSeparator();
    root.addItem (10000, "Open Preset Browser...");
    root.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (presetArea)),
        [this] (int r)
        {
            if (r == 10000) { if (onBrowse) onBrowse(); }
            else if (r > 0) ctx.proc.getPresets().loadIndex (r - 1);
        });
}

void HeaderBar::showRandomMenu()
{
    auto& s = ctx.proc.getSession();
    PopupMenu m;
    m.addSectionHeader ("Randomize  (intensity " + String ((int) (s.intensity * 100)) + " %)");
    m.addItem (1, "Randomize Classic");
    m.addItem (2, "Randomize Experimental");
    m.addItem (3, "Randomize Cinema");
    m.addItem (4, "Randomize Master Effects");
    m.addItem (5, "Randomize Entire System");
    m.addSeparator();
    m.addItem (11, "Mutate Classic");
    m.addItem (12, "Mutate Experimental");
    m.addItem (13, "Mutate Cinema");
    m.addItem (14, "Mutate Master Effects");
    m.addItem (15, "Mutate Entire System");
    m.addSeparator();
    PopupMenu inten;
    for (int i = 1; i <= 10; ++i) inten.addItem (100 + i, String (i * 10) + " %", true, std::abs (s.intensity - i * 0.1f) < 0.01f);
    m.addSubMenu ("Intensity", inten);
    m.addItem (20, "Undo / Redo last change", s.canUndo());
    m.addItem (21, "Copy A to B");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&randomBtn), [this] (int r)
    {
        auto& ss = ctx.proc.getSession();
        using S = SessionTools::Scope;
        const S scopes[] = { S::Classic, S::Experimental, S::Cinema, S::MasterEffects, S::Everything };
        if (r >= 1 && r <= 5) ss.randomize (scopes[r - 1], ss.intensity, false);
        else if (r >= 11 && r <= 15) ss.randomize (scopes[r - 11], ss.intensity, true);
        else if (r > 100 && r <= 110) ss.intensity = (r - 100) * 0.1f;
        else if (r == 20) ss.undo();
        else if (r == 21) ss.copyAToB();
    });
}

void HeaderBar::showSaveDialog()
{
    auto* w = new AlertWindow ("Save Preset", "Store the complete TAPECRAFT state as a user preset.", MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&getLookAndFeel());
    w->addTextEditor ("name", ctx.proc.getPresets().currentName(), "Name");
    w->addTextEditor ("category", "User", "Category");
    w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    w->enterModalState (true, ModalCallbackFunction::create ([this, w] (int result)
    {
        if (result == 1)
            ctx.proc.getPresets().save (w->getTextEditorContents ("name"), w->getTextEditorContents ("category"));
    }), true);
}

} // namespace tc
