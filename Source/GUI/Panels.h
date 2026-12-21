// Main-view panels. Layout is designed on a 1500 x 1000 canvas (scaled by the editor).
#pragma once
#include "Meters.h"

namespace tc
{

// Metal module with title bar, screws and optional "ON" switch.
class SectionPanel : public juce::Component
{
public:
    SectionPanel (UiContext& c, juce::String title, int onParam = -1, int advancedTab = -1);
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (10).withTrimmedTop (titleHeight - 4); }
    void collectAnimated (juce::Array<Animated*>& list);

protected:
    template <typename T, typename... Args>
    T& make (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto& ref = *c;
        addAndMakeVisible (ref);
        owned.push_back (std::move (c));
        if (auto* a = dynamic_cast<Animated*> (&ref)) animated.add (a);
        return ref;
    }

    UiContext& ctx;
    juce::String title;
    int titleHeight = 40;
    std::unique_ptr<HardwareButton> onButton;
    std::unique_ptr<juce::TextButton> advButton;
    juce::Array<Animated*> animated;
    std::vector<std::unique_ptr<juce::Component>> owned;
};

class ClassicPanel : public SectionPanel
{
public:
    explicit ClassicPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    ParamCombo *machine, *tape;
    SegmentedChoice* speed;
    VUMeter* vu;
    std::vector<Knob*> knobs;
};

class ExperimentalPanel : public SectionPanel
{
public:
    explicit ExperimentalPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    ModeSelector* mode;
    WaveDisplay* wave;
    std::vector<ValueDisplay*> displays;
    std::vector<juce::Component*> cells;
    LedButton* reverse;
};

class CinemaPanel : public SectionPanel
{
public:
    explicit CinemaPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    ModeSelector* mode;
    SpectrumDisplay* spectrum;
    std::vector<ValueDisplay*> displays;
    std::vector<Knob*> knobs;
};

class MixerPanel : public SectionPanel
{
public:
    explicit MixerPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    struct Strip { Fader* fader; BarMeter* meter; Knob* pan; Knob* width; HardwareButton* solo; HardwareButton* mute; ValueDisplay* level; };
    Strip strips[3];
    LedButton* unity;
};

class SendMatrixPanel : public SectionPanel
{
public:
    explicit SendMatrixPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    std::vector<Knob*> knobs;          // row-major: 3 rows x 5
    std::vector<LedButton*> pre, on;
};

class RoutingPanel : public SectionPanel, public Animated
{
public:
    explicit RoutingPanel (UiContext& c);
    void resized() override;
    void tick (float) override;
private:
    ModeSelector* mode;
    RoutingDiagram* diagram;
    ParamCombo *order, *hybrid;
};

class ReelsPanel : public juce::Component, public Animated
{
public:
    explicit ReelsPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
    void tick (float dt) override;
    TapeReels& getReels() { return reels; }
private:
    UiContext& ctx;
    TapeReels reels;
};

class MasterEffectsPanel : public SectionPanel
{
public:
    explicit MasterEffectsPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    struct Module { juce::String name; LedButton* on; juce::Component* selector; std::vector<Knob*> knobs; juce::TextButton* more; };
    std::vector<Module> modules;
};

class MasterOutPanel : public SectionPanel, public Animated
{
public:
    explicit MasterOutPanel (UiContext& c);
    void resized() override;
    void paint (juce::Graphics&) override;
    void tick (float) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    VUMeter *vuL, *vuR;
    Knob* volume;
    LedButton *limiter, *mono, *bypass;
    float peakL = 0.f, peakR = 0.f, holdL = -60.f, holdR = -60.f, gr = 0.f, corr = 1.f;
    bool clip = false;
    juce::Rectangle<int> clipArea;
};

class HeaderBar : public juce::Component, public juce::ChangeListener, public Animated
{
public:
    explicit HeaderBar (UiContext& c, std::function<void()> openBrowser, std::function<void()> toggleAdvanced);
    ~HeaderBar() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
    void mouseUp (const juce::MouseEvent&) override;
    void tick (float) override;
    void setAdvancedShown (bool b) { advanced.setToggleState (b, juce::dontSendNotification); }

private:
    void showPresetMenu();
    void showRandomMenu();
    void showSaveDialog();
    UiContext& ctx;
    HardwareButton engClassic, engExp, engCinema;
    juce::TextButton abA { "A" }, abB { "B" }, randomBtn { "RND" }, prev { "<" }, next { ">" }, save { "SAVE" }, browse { "..." }, advanced { "ADV" };
    juce::Rectangle<int> presetArea;
    std::function<void()> onBrowse, onAdvanced;
};

} // namespace tc
