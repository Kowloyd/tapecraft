// Displays and meters (all read lock-free SharedState written by the audio thread).
#pragma once
#include "Widgets.h"
#include <juce_dsp/juce_dsp.h>

namespace tc
{

class Animated
{
public:
    virtual ~Animated() = default;
    virtual void tick (float dtSeconds) = 0;
};

// Analog VU meter with 300 ms ballistics (reads RMS).
class VUMeter : public juce::Component, public Animated
{
public:
    VUMeter (std::function<float()> levelSource, juce::String caption) : source (std::move (levelSource)), text (std::move (caption)) {}
    void tick (float dt) override;
    void paint (juce::Graphics&) override;
private:
    std::function<float()> source;
    juce::String text;
    float needle = 0.f;   // VU units -20..+3 mapped to 0..1
    float peakHold = 0.f;
};

// Segmented LED bar (engine channel meters).
class BarMeter : public juce::Component, public Animated
{
public:
    BarMeter (StereoMeter& m) : meter (m) {}
    void tick (float dt) override;
    void paint (juce::Graphics&) override;
private:
    StereoMeter& meter;
    float l = 0.f, r = 0.f;
};

// Experimental engine display: scrolling peak history of the wet output.
class WaveDisplay : public juce::Component, public Animated
{
public:
    explicit WaveDisplay (SharedState& s) : shared (s) {}
    void tick (float) override { repaint(); }
    void paint (juce::Graphics&) override;
private:
    SharedState& shared;
};

// Cinema engine display: GUI-side FFT of the Cinema wet output.
class SpectrumDisplay : public juce::Component, public Animated
{
public:
    explicit SpectrumDisplay (SharedState& s);
    void tick (float) override;
    void paint (juce::Graphics&) override;
private:
    SharedState& shared;
    juce::dsp::FFT fft { 11 };
    std::vector<float> fftData, window;
    std::array<float, 72> bands {};
};

// Animated tape reels; click toggles the Classic transport (Tape Stop / Tape Start).
class TapeReels : public juce::Component, public Animated, public juce::SettableTooltipClient
{
public:
    explicit TapeReels (UiContext& c);
    void tick (float dt) override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void drawReel (juce::Graphics&, juce::Point<float> c, float radius, float angle, float fill) const;
    UiContext& ctx;
    float angle = 0.f;
    std::unique_ptr<juce::ParameterAttachment> transport;
    float running = 1.f;
};

// Signal-flow diagram for the current routing.
class RoutingDiagram : public juce::Component, public Animated
{
public:
    explicit RoutingDiagram (UiContext& c) : ctx (c) {}
    void tick (float) override { repaint(); }
    void paint (juce::Graphics&) override;
private:
    UiContext& ctx;
};

} // namespace tc
