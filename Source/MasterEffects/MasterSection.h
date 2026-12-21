// MasterSection — shared send-effect buses (one instance each: Reverb, Delay, Modulation, Spatial),
// return levels, master inserts (Saturation -> EQ), master volume, look-ahead limiter, mono monitor,
// global bypass (latency-matched crossfade), output metering, clip indication, correlation.
#pragma once
#include "ReverbFX.h"
#include "DelayFX.h"
#include "ModulationFX.h"
#include "SpatialFX.h"
#include "SaturationFX.h"
#include "MasterEQ.h"
#include "Limiter.h"
#include "../Mixer/ChannelStrip.h"
#include "../Core/SharedState.h"

namespace tc
{

class MasterSection
{
public:
    void setSharedState (SharedState* s) noexcept { shared = s; }
    void prepare (double sampleRate, int oversamplingIndex, int upstreamLatency);
    void reset();
    int getLatencySamples() const noexcept { return saturation.getLatencySamples() + limiter.getLatencySamples(); }

    // mix: engine mix (in-place -> master output). dryIn: plugin input (for bypass, not delayed).
    void process (float* L, float* R, const float* dryInL, const float* dryInR, SendBuses& sends, int n, const ProcessContext& ctx) noexcept;

private:
    struct FxSlot
    {
        dsp::Ramp onRamp;
        juce::SmoothedValue<float> ret;
        bool suspended = false;
    };
    bool runSlot (FxSlot& s, bool on, float returnLevel) noexcept;   // returns whether to process

    SharedState* shared = nullptr;
    double fs = 48000.0;
    int totalLatency = 0;
    float rmsCoef = 0.1f;

    ReverbFX reverb; DelayFX delay; ModulationFX modulation; SpatialFX spatial;
    SaturationFX saturation; MasterEQ eq; Limiter limiter;
    FxSlot fx[4];
    dsp::Ramp satOn, eqOn, bypassRamp;
    juce::SmoothedValue<float> masterGain;
    dsp::DelayLine bypassDelay[2], satBypassDelay[2];
    std::array<float, kControlBlock> wetL {}, wetR {}, tL {}, tR {};
    double corrNum = 0.0, corrL = 0.0, corrR = 0.0;
};

} // namespace tc
