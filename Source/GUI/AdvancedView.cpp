#include "AdvancedView.h"

namespace tc
{
using namespace juce;

namespace
{
struct Group { const char* heading; int first; int last; };

std::vector<Group> groupsForTab (int tab)
{
    switch (tab)
    {
        case 0: return { { "Machine & Tape", CL_ON, CL_ALIGN }, { "Record / Tape Model", CL_INPUT, CL_HEADROOM },
                         { "Noise, Transport & Wear", CL_AGE, CL_STOPTIME }, { "Output", CL_OUTPUT, CL_MIX } };
        case 1: return { { "Core", EX_ON, EX_MIX }, { "Granular & Glitch", EX_GSIZE, EX_GLDIV }, { "Magnetic Feedback", EX_FEEDBACK, EX_FBDIFF },
                         { "Tape Degradation", EX_AGE, EX_NOISE }, { "Magnetic Instability", EX_WOW, EX_LFODIV },
                         { "Freeze / Reverse / Tape Loop", EX_LOOP_ON, EX_STOPTIME }, { "Spectral Tape Processor", EX_SPMIX, EX_SPRAND } };
        case 2: return { { "Core", CI_ON, CI_MIX }, { "Cinematic Space", CI_SIZE, CI_TEXTURE }, { "Infinite Sustain", CI_FREEZE, CI_HARMMOV },
                         { "Spectral Atmosphere", CI_SPMIX, CI_SPMORPH }, { "Time Evolution", CI_EVOL, CI_EVMORPH } };
        case 3: return { { "Layer 1", CI_L1_ON, CI_L1_FILT }, { "Layer 2", CI_L2_ON, CI_L2_FILT },
                         { "Layer 3", CI_L3_ON, CI_L3_FILT }, { "Layer 4", CI_L4_ON, CI_L4_FILT } };
        case 4: return { { "Routing", ROUTING_MODE, HYBRID_TOPO }, { "Mixer", MIX_UNITY, MIX_UNITY },
                         { "Classic Channel & Sends", CL_LEVEL, CL_SND_ON }, { "Experimental Channel & Sends", EX_LEVEL, EX_SND_ON },
                         { "Cinema Channel & Sends", CI_LEVEL, CI_SND_ON },
                         { "Engine Inputs", CL_INPUT, CL_INPUT }, { "", EX_INPUT, EX_INPUT }, { "", CI_INPUT, CI_INPUT } };
        case 5:  return { { "Reverb", REV_ON, REV_MIX } };
        case 6:  return { { "Delay", DLY_ON, DLY_MIX } };
        case 7:  return { { "Modulation", MOD_ON, MOD_MIX } };
        case 8:  return { { "Spatial", SPC_ON, SPC_MIX } };
        case 9:  return { { "Saturation", SAT_ON, SAT_MIX } };
        case 10: return { { "Master EQ", EQ_ON, EQ_TILT } };
        case 13: return { { "Quality", OVERSAMPLING, LOW_LATENCY }, { "Master Output", MASTER_VOL, GLOBAL_BYPASS } };
        default: return {};
    }
}

// Generic page generated from parameter groups.
class GridPage : public Component
{
public:
    GridPage (UiContext& c, const std::vector<Group>& gs, int width) : ctx (c), groups (gs)
    {
        for (const auto& g : groups)
            for (int i = g.first; i <= g.last; ++i)
            {
                const auto& d = paramDef (i);
                std::unique_ptr<Component> comp;
                switch (d.type)
                {
                    case ParamDef::Float: case ParamDef::Int: comp = std::make_unique<Knob> (ctx, i, String(), Knob::Small); break;
                    case ParamDef::Choice: comp = std::make_unique<ParamCombo> (ctx, i); break;
                    case ParamDef::Bool: comp = std::make_unique<LedButton> (ctx, i, d.name); break;
                }
                addAndMakeVisible (*comp);
                items.push_back ({ i, std::move (comp) });
            }
        layout (width);
    }

    void layout (int width)
    {
        int y = 0;
        size_t item = 0;
        headings.clear();
        for (const auto& g : groups)
        {
            if (String (g.heading).isNotEmpty())
            {
                headings.push_back ({ String (g.heading), y });
                y += 26;
            }
            int x = 0, rowH = 0;
            for (int i = g.first; i <= g.last; ++i, ++item)
            {
                const auto type = paramDef (i).type;
                const int w = type == ParamDef::Float || type == ParamDef::Int ? 96 : 200;
                const int h = type == ParamDef::Float || type == ParamDef::Int ? 86 : (type == ParamDef::Choice ? 50 : 30);
                if (x + w > width) { x = 0; y += rowH + 6; rowH = 0; }
                auto b = Rectangle<int> (x, y, w, h);
                if (type == ParamDef::Choice) { labels.push_back ({ paramDef (i).name, b.removeFromTop (18) }); b = b.reduced (4, 2); }
                items[item].second->setBounds (b.reduced (2));
                x += w + 4;
                rowH = jmax (rowH, h);
            }
            y += rowH + 14;
        }
        setSize (width, y + 10);
    }

    void paint (Graphics& g) override
    {
        for (const auto& h : headings)
        {
            g.setColour (theme::amber);
            g.setFont (theme::condensed (15.f));
            g.drawText (h.first.toUpperCase(), 0, h.second, getWidth(), 22, Justification::centredLeft, false);
            g.setColour (theme::amber.withAlpha (0.25f));
            g.drawHorizontalLine (h.second + 22, 0.f, (float) getWidth());
        }
        g.setColour (theme::creamDim);
        g.setFont (theme::condensed (12.f, false));
        for (const auto& l : labels) g.drawText (l.first, l.second.reduced (4, 0), Justification::centredLeft, true);
    }

private:
    UiContext& ctx;
    std::vector<Group> groups;
    std::vector<std::pair<int, std::unique_ptr<Component>>> items;
    std::vector<std::pair<String, int>> headings;
    std::vector<std::pair<String, Rectangle<int>>> labels;
};

// Modulation matrix page: sources + 8 slot rows with live source activity.
class ModMatrixPage : public Component, public Animated
{
public:
    ModMatrixPage (UiContext& c, int width) : ctx (c), sources (c, { { "Modulation Sources", LFO1_RATE, ENV_RELEASE } }, width)
    {
        addAndMakeVisible (sources);
        constexpr int stride = MM2_ON - MM1_ON;
        for (int s = 0; s < kNumModSlots; ++s)
        {
            const int b = MM1_ON + s * stride;
            Row r;
            r.on = std::make_unique<LedButton> (ctx, b, "SLOT " + String (s + 1));
            r.src = std::make_unique<ParamCombo> (ctx, b + 1);
            r.dst = std::make_unique<ParamCombo> (ctx, b + 2);
            r.amt = std::make_unique<Knob> (ctx, b + 3, "Amount", Knob::Small);
            r.pol = std::make_unique<ParamCombo> (ctx, b + 4);
            r.cc = std::make_unique<ValueDisplay> (ctx, b + 5, "CC");
            for (Component* comp : { (Component*) r.on.get(), (Component*) r.src.get(), (Component*) r.dst.get(), (Component*) r.amt.get(), (Component*) r.pol.get(), (Component*) r.cc.get() })
                addAndMakeVisible (comp);
            rows.push_back (std::move (r));
        }
        const int top = sources.getHeight() + 30;
        for (int s = 0; s < kNumModSlots; ++s)
        {
            auto& r = rows[(size_t) s];
            const int y = top + s * 70;
            r.on->setBounds (0, y + 24, 90, 24);
            r.src->setBounds (96, y + 22, 170, 28);
            r.dst->setBounds (272, y + 22, 230, 28);
            r.amt->setBounds (510, y, 80, 68);
            r.pol->setBounds (600, y + 22, 110, 28);
            r.cc->setBounds (720, y + 8, 70, 44);
            r.meterArea = { 800, y + 30, 200, 10 };
        }
        setSize (width, top + kNumModSlots * 70 + 20);
    }

    void tick (float) override { repaint(); }

    void paint (Graphics& g) override
    {
        const int top = sources.getHeight() + 6;
        g.setColour (theme::amber);
        g.setFont (theme::condensed (15.f));
        g.drawText ("MODULATION MATRIX  (source  >  destination,  amount,  polarity)", 0, top, getWidth(), 22, Justification::centredLeft, false);
        auto& b = ctx.proc.getBridge();
        constexpr int stride = MM2_ON - MM1_ON;
        for (int s = 0; s < kNumModSlots; ++s)
        {
            const auto& r = rows[(size_t) s];
            const int base = MM1_ON + s * stride;
            const int src = (int) std::lround (b.raw (base + 1));
            float v = ctx.proc.getShared().modSourceValues[(size_t) jlimit (0, 7, src)].load();
            const bool on = b.raw (base) >= 0.5f;
            auto bar = r.meterArea.toFloat();
            TapecraftLookAndFeel::drawInset (g, bar, 2.f);
            const float cx = bar.getCentreX(), x = cx + v * bar.getWidth() * 0.5f;
            g.setColour (on ? theme::amber : theme::creamDim.withAlpha (0.3f));
            g.fillRect (Rectangle<float> (jmin (cx, x), bar.getY() + 1.f, std::abs (x - cx), bar.getHeight() - 2.f));
            g.setColour (Colours::black.withAlpha (0.4f));
            g.drawHorizontalLine (r.meterArea.getBottom() + 22, 0.f, (float) getWidth());
        }
    }

private:
    struct Row
    {
        std::unique_ptr<LedButton> on;
        std::unique_ptr<ParamCombo> src, dst, pol;
        std::unique_ptr<Knob> amt;
        std::unique_ptr<ValueDisplay> cc;
        Rectangle<int> meterArea;
    };
    UiContext& ctx;
    GridPage sources;
    std::vector<Row> rows;
};

// Horizontal intensity control (non-automatable session setting of Randomize / Mutate).
class IntensityBar : public Component
{
public:
    explicit IntensityBar (float& v) : value (v) {}
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        TapecraftLookAndFeel::drawInset (g, r, 3.f);
        auto fill = r.reduced (2.f);
        g.setColour (theme::amber);
        g.fillRoundedRectangle (fill.withWidth (fill.getWidth() * value), 2.f);
        g.setColour (theme::cream);
        g.setFont (theme::condensed (13.f));
        g.drawText ("INTENSITY " + String ((int) std::lround (value * 100)) + " %", r, Justification::centred, false);
    }
    void mouseDown (const MouseEvent& e) override { set (e); }
    void mouseDrag (const MouseEvent& e) override { set (e); }
private:
    void set (const MouseEvent& e) { value = jlimit (0.f, 1.f, e.position.x / (float) getWidth()); repaint(); }
    float& value;
};

class MorphPage : public Component, public Animated
{
public:
    MorphPage (UiContext& c, int width) : ctx (c), morphOn (c, MORPH_ON, "MORPH ACTIVE"), morph (c, MORPH_AMOUNT, "Morph A > B", Knob::Large),
                                          intensity (c.proc.getSession().intensity)
    {
        for (auto* comp : std::initializer_list<Component*> { &morphOn, &morph, &storeA, &storeB, &intensity, &undo })
            addAndMakeVisible (comp);
        storeA.onClick = [this] { ctx.proc.getSession().storeMorphA(); };
        storeB.onClick = [this] { ctx.proc.getSession().storeMorphB(); };
        undo.onClick = [this] { ctx.proc.getSession().undo(); };
        const char* names[] = { "Randomize Classic", "Randomize Experimental", "Randomize Cinema", "Randomize Master FX", "Randomize Everything",
                                "Mutate Classic", "Mutate Experimental", "Mutate Cinema", "Mutate Master FX", "Mutate Everything" };
        for (int i = 0; i < 10; ++i)
        {
            auto* b = randomButtons.add (new TextButton (names[i]));
            addAndMakeVisible (b);
            b->onClick = [this, i]
            {
                using S = SessionTools::Scope;
                const S scopes[] = { S::Classic, S::Experimental, S::Cinema, S::MasterEffects, S::Everything };
                auto& s = ctx.proc.getSession();
                s.randomize (scopes[i % 5], s.intensity, i >= 5);
            };
        }
        morphOn.setBounds (0, 30, 200, 26);
        storeA.setBounds (0, 66, 140, 32);
        storeB.setBounds (150, 66, 140, 32);
        morph.setBounds (310, 20, 140, 140);
        intensity.setBounds (0, 210, 450, 30);
        for (int i = 0; i < 10; ++i) randomButtons[i]->setBounds ((i % 5) * 186, 250 + (i / 5) * 40, 180, 32);
        undo.setBounds (0, 340, 180, 32);
        setSize (width, 400);
    }
    void tick (float) override
    {
        storeA.setToggleState (ctx.proc.getBridge().hasMorphSlot (0), dontSendNotification);
        storeB.setToggleState (ctx.proc.getBridge().hasMorphSlot (1), dontSendNotification);
        undo.setEnabled (ctx.proc.getSession().canUndo());
    }
    void paint (Graphics& g) override
    {
        g.setColour (theme::amber);
        g.setFont (theme::condensed (15.f));
        g.drawText ("MORPH  (store state A and B, then sweep or automate Morph)", 0, 0, getWidth(), 22, Justification::centredLeft, false);
        g.drawText ("RANDOMIZE / MUTATE  (right-click any control > Lock for Randomize)", 0, 180, getWidth(), 22, Justification::centredLeft, false);
        g.setColour (theme::creamDim);
        g.setFont (theme::condensed (12.f, false));
        g.drawText ("Morph interpolates every continuous parameter between the snapshots; switches change at 50 %.", 0, 110, 300, 60, Justification::topLeft, true);
    }
private:
    UiContext& ctx;
    LedButton morphOn;
    Knob morph;
    TextButton storeA { "STORE A" }, storeB { "STORE B" }, undo { "UNDO / REDO" };
    IntensityBar intensity;
    OwnedArray<TextButton> randomButtons;
};

class SettingsPage : public Component, public Animated
{
public:
    SettingsPage (UiContext& c, int width, std::function<void (float)> setScale) : ctx (c), grid (c, groupsForTab (13), width), onScale (std::move (setScale))
    {
        addAndMakeVisible (grid);
        addAndMakeVisible (scale);
        addAndMakeVisible (clearMidi);
        for (int s : { 50, 75, 100, 125, 150 }) scale.addItem (String (s) + " %", s);
        scale.setSelectedId (jlimit (50, 150, (int) std::lround (ctx.proc.uiScale * 100 / 25) * 25), dontSendNotification);
        scale.onChange = [this] { if (onScale) onScale (scale.getSelectedId() / 100.f); };
        clearMidi.onClick = [this] { ctx.proc.getMidiLearn().clearAll(); };
        const int y = grid.getHeight() + 30;
        scale.setBounds (120, y, 120, 28);
        clearMidi.setBounds (0, y + 70, 160, 28);
        setSize (width, y + 420);
    }
    void tick (float) override { repaint(); }
    void paint (Graphics& g) override
    {
        const int y = grid.getHeight() + 30;
        g.setColour (theme::cream);
        g.setFont (theme::condensed (14.f));
        g.drawText ("GUI SCALE", 0, y, 110, 28, Justification::centredLeft, false);
        g.setColour (theme::amber);
        g.setFont (theme::condensed (15.f));
        g.drawText ("MIDI CC MAPPINGS  (right-click a control > MIDI Learn)", 0, y + 40, getWidth(), 22, Justification::centredLeft, false);
        g.setColour (theme::cream);
        g.setFont (theme::condensed (13.f, false));
        int line = 0;
        for (int cc = 0; cc < 128; ++cc)
            for (int p = 0; p < kNumParams; ++p)
                if (ctx.proc.getMidiLearn().ccForParam (p) == cc)
                {
                    g.drawText ("CC " + String (cc) + "  >  " + paramDef (p).name, 180 + (line / 12) * 260, y + 70 + (line % 12) * 18, 250, 18, Justification::centredLeft, true);
                    ++line;
                }
        if (line == 0) g.drawText ("No mappings.", 180, y + 70, 300, 18, Justification::centredLeft, false);
        const int learn = ctx.proc.getMidiLearn().learningParam();
        if (learn >= 0)
        {
            g.setColour (theme::amber);
            g.drawText ("Learning: move a MIDI controller for  " + String (paramDef (learn).name), 0, y + 110, 600, 18, Justification::centredLeft, false);
        }
        const double sr = ctx.proc.getSampleRate() > 0 ? ctx.proc.getSampleRate() : 48000.0;
        g.setColour (theme::creamDim);
        g.drawText ("Reported latency: " + String (ctx.proc.getShared().latencySamples.load()) + " samples ("
                    + String (ctx.proc.getShared().latencySamples.load() * 1000.0 / sr, 2) + " ms)", 0, y + 140, 600, 18, Justification::centredLeft, false);
    }
private:
    UiContext& ctx;
    GridPage grid;
    ComboBox scale;
    TextButton clearMidi { "CLEAR ALL MIDI" };
    std::function<void (float)> onScale;
};
} // namespace

StringArray AdvancedView::tabNames()
{
    return { "CLASSIC", "EXPERIMENTAL", "CINEMA", "LAYERS", "MIXER / SENDS", "REVERB", "DELAY", "MODULATION",
             "SPATIAL", "SATURATION", "EQ", "MOD MATRIX", "MORPH / RANDOM", "SETTINGS" };
}

AdvancedView::AdvancedView (UiContext& c, std::function<void (float)> setScale, std::function<void()> close)
    : ctx (c), onScale (std::move (setScale)), onClose (std::move (close))
{
    const auto names = tabNames();
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = tabButtons.add (new TextButton (names[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { showTab (i); };
        addAndMakeVisible (b);
    }
    closeButton.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (closeButton);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);
}

AdvancedView::~AdvancedView() { viewport.setViewedComponent (nullptr, false); }

void AdvancedView::showTab (int tab)
{
    if (tab < 0) tab = current;
    current = jlimit (0, tabNames().size() - 1, tab);
    ctx.proc.advancedTab = current;
    for (int i = 0; i < tabButtons.size(); ++i) tabButtons[i]->setToggleState (i == current, dontSendNotification);

    viewport.setViewedComponent (nullptr, false);
    pageAnimated.clear();
    const int w = jmax (400, viewport.getMaximumVisibleWidth() - 12);
    if (current == 11)      { auto p = std::make_unique<ModMatrixPage> (ctx, w); pageAnimated.add (p.get()); page = std::move (p); }
    else if (current == 12) { auto p = std::make_unique<MorphPage> (ctx, w); pageAnimated.add (p.get()); page = std::move (p); }
    else if (current == 13) { auto p = std::make_unique<SettingsPage> (ctx, w, onScale); pageAnimated.add (p.get()); page = std::move (p); }
    else page = std::make_unique<GridPage> (ctx, groupsForTab (current), w);
    viewport.setViewedComponent (page.get(), false);
}

void AdvancedView::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto bar = r.removeFromTop (34);
    closeButton.setBounds (bar.removeFromRight (80));
    const int bw = bar.getWidth() / jmax (1, tabButtons.size());
    for (auto* b : tabButtons) b->setBounds (bar.removeFromLeft (bw).reduced (2, 0));
    r.removeFromTop (10);
    viewport.setBounds (r);
    showTab (current);
}

void AdvancedView::tick (float dt)
{
    for (auto* a : pageAnimated) a->tick (dt);
}

void AdvancedView::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.35f));
    TapecraftLookAndFeel::drawMetalPanel (g, getLocalBounds().toFloat().reduced (2.f), 6.f);
}

} // namespace tc
