// MainPanel — the 1500 x 1000 hardware face. Scaled as a whole by the editor (50 % .. 150 %).
#pragma once
#include "Panels.h"
#include "AdvancedView.h"
#include "PresetBrowser.h"

namespace tc
{

class MainPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int kWidth = 1500, kHeight = 1000;

    MainPanel (TapecraftProcessor& p, std::function<void (float)> setScale);
    ~MainPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    void showAdvanced (int tab);
    void hideOverlays();

private:
    void timerCallback() override;
    void drawWood (juce::Graphics&, juce::Rectangle<float>) const;

    UiContext ctx;
    HeaderBar header;
    ClassicPanel classic;
    ExperimentalPanel experimental;
    CinemaPanel cinema;
    MixerPanel mixer;
    SendMatrixPanel sendMatrix;
    RoutingPanel routing;
    ReelsPanel reels;
    MasterEffectsPanel masterFx;
    MasterOutPanel masterOut;
    std::unique_ptr<AdvancedView> advanced;
    std::unique_ptr<PresetBrowser> browser;
    juce::Array<Animated*> animated;
    juce::Image woodTexture;
    double lastTick = 0.0;
};

} // namespace tc
