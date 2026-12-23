// Reusable, parameter-bound GUI components. Every widget is attached to a real parameter.
#pragma once
#include "TapecraftLookAndFeel.h"
#include "../Core/PluginProcessor.h"

namespace tc
{

struct UiContext
{
    TapecraftProcessor& proc;
    std::function<void (int tab)> openAdvanced;    // opens the Advanced View at a tab
    juce::RangedAudioParameter& p (int index) const { return *proc.param (index); }
};

// Components refreshed by the editor's 30 Hz timer.
class Animated
{
public:
    virtual ~Animated() = default;
    virtual void tick (float dtSeconds) = 0;
};

// Right-click menu shared by all parameter widgets: MIDI Learn / Unlearn, Randomize lock, default, advanced.
void showParameterMenu (UiContext& ctx, int paramIndex, juce::Component* target);

// ------------------------------------------------------------------------------------------
class Knob : public juce::Component, public juce::SettableTooltipClient, public Animated
{
public:
    enum Size { Tiny, Small, Medium, Large };   // Tiny = knob only (send matrix)
    Knob (UiContext& ctx, int paramIndex, juce::String label = {}, Size size = Medium, bool silver = false);

    void setRangeLabels (juce::String lo, juce::String hi) { loText = std::move (lo); hiText = std::move (hi); repaint(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void paintOverChildren (juce::Graphics&) override;   // live modulation ring
    void tick (float) override;
    juce::Slider& getSlider() noexcept { return slider; }

private:
    UiContext& ctx;
    int index;
    float modValue = -1.f;                               // normalized modulated value, -1 = not modulated
    juce::String label, loText, hiText;
    Size size;
    juce::Slider slider;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

class Fader : public juce::Component
{
public:
    Fader (UiContext& ctx, int paramIndex);
    void resized() override { slider.setBounds (getLocalBounds()); }
    void mouseDown (const juce::MouseEvent&) override;
private:
    UiContext& ctx;
    int index;
    juce::Slider slider;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

class LedButton : public juce::ToggleButton
{
public:
    LedButton (UiContext& ctx, int paramIndex, juce::String text = {}, juce::Colour led = juce::Colour (0xffffa53a));
    void mouseDown (const juce::MouseEvent&) override;
private:
    UiContext& ctx;
    int index;
    std::unique_ptr<juce::ButtonParameterAttachment> attachment;
};

// Bool parameter shown as a raised hardware button with an LED (header engine switches, S/M, etc.)
class HardwareButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    HardwareButton (UiContext& ctx, int paramIndex, juce::String text, bool showLed = true);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    UiContext& ctx;
    int index;
    juce::String text;
    bool led;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    float value = 0.f;
};

// Radio list of LEDs bound to a choice parameter (engine modes, routing modes).
class ModeSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
    ModeSelector (UiContext& ctx, int paramIndex, juce::StringArray labels = {}, bool horizontal = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::Rectangle<int> itemBounds (int i) const;
    UiContext& ctx;
    int index;
    juce::StringArray items;
    bool horiz;
    int selected = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// Segmented buttons bound to a choice parameter (tape speed 7.5 | 15 | 30).
class SegmentedChoice : public juce::Component
{
public:
    SegmentedChoice (UiContext& ctx, int paramIndex, juce::StringArray labels);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    UiContext& ctx;
    int index;
    juce::StringArray items;
    int selected = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

class ParamCombo : public juce::ComboBox
{
public:
    ParamCombo (UiContext& ctx, int paramIndex);
private:
    std::unique_ptr<juce::ComboBoxParameterAttachment> attachment;
};

// Digital read-out box with label; drag vertically to edit, double-click to reset.
class ValueDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    ValueDisplay (UiContext& ctx, int paramIndex, juce::String label);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    UiContext& ctx;
    int index;
    juce::String label;
    float dragStartNorm = 0.f;
    bool dragging = false;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

} // namespace tc
