// AdvancedView — every parameter of TAPECRAFT, organised in tabs (generated from the parameter
// table, so nothing can be left unconnected), plus the Modulation Matrix, Morph / Randomize and
// Settings (oversampling, low latency, GUI scale, MIDI mappings).
#pragma once
#include "Meters.h"

namespace tc
{

class AdvancedView : public juce::Component, public Animated
{
public:
    AdvancedView (UiContext& c, std::function<void (float)> setScale, std::function<void()> close);
    ~AdvancedView() override;
    void showTab (int tab);
    int currentTab() const noexcept { return current; }
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick (float dt) override;

    static juce::StringArray tabNames();

private:
    UiContext& ctx;
    std::function<void (float)> onScale;
    std::function<void()> onClose;
    juce::OwnedArray<juce::TextButton> tabButtons;
    juce::TextButton closeButton { "CLOSE" };
    juce::Viewport viewport;
    std::unique_ptr<juce::Component> page;
    juce::Array<Animated*> pageAnimated;
    int current = 0;
};

} // namespace tc
