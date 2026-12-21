// Router — engine mixer & signal routing (Parallel / Serial with selectable order / Hybrid).
//
// * Latency is constant for every topology: each topology is padded to the sum of the engine
//   latencies, which is what the host is told. Parallel branches are time-aligned.
// * Routing changes fade the router output out (8 ms), switch, clear alignment lines, fade in.
// * Engines that are OFF and fully faded out are suspended (no DSP) and reset when re-enabled.
// * Parallel: mute/solo silence a channel; Serial/Hybrid-chain: mute/solo bypass an engine.
// * Unity Sum: parallel sums are normalised by N^-0.75 (audible engines), smoothed.
#pragma once
#include "../Engines/EngineBase.h"
#include "../Mixer/ChannelStrip.h"
#include "../Core/SharedState.h"

namespace tc
{

class Router
{
public:
    void setEngines (EngineBase* classic, EngineBase* experimental, EngineBase* cinema) noexcept
    {
        engines[0] = classic; engines[1] = experimental; engines[2] = cinema;
    }
    void setSharedState (SharedState* s) noexcept { shared = s; }

    void prepare (double sampleRate);    // engines must be prepared first (latency known)
    void reset();
    int getLatencySamples() const noexcept { return totalLatency; }

    void process (const float* inL, const float* inR, float* outL, float* outR,
                  SendBuses& sends, int n, const ProcessContext& ctx) noexcept;

private:
    struct Slot
    {
        EngineBase* engine = nullptr;
        ChannelStrip strip;
        dsp::Ramp active;
        bool suspended = false;
        int latency = 0;
        dsp::DelayLine through[2];     // serial bypass path (delay = engine latency)
        dsp::DelayLine align[2];       // parallel alignment
        std::array<float, kControlBlock> L {}, R {}, gain {};
    };

    struct Topology { int mode = 0, order = 0, hybrid = 0; bool operator!= (const Topology& o) const noexcept { return mode != o.mode || order != o.order || hybrid != o.hybrid; } };

    void runEngine (int idx, float* L, float* R, int n, const ProcessContext& ctx) noexcept;
    int  processParallel (const int* idx, int count, const float* inL, const float* inR, float* outL, float* outR,
                          SendBuses& sends, int n, const ProcessContext& ctx) noexcept;
    void processSerialSlot (int idx, float* L, float* R, SendBuses& sends, int n, const ProcessContext& ctx) noexcept;
    int  topologyLatency (const Topology& t) const noexcept;
    bool isAudible (int idx, const ParamValues& p) const noexcept;
    void clearAlignment() noexcept;

    EngineBase* engines[kNumEngines] {};
    Slot slots[kNumEngines];
    SharedState* shared = nullptr;
    double fs = 48000.0;
    int totalLatency = 0;
    float rmsCoef = 0.1f;

    Topology current, pending;
    dsp::Ramp routeFade;
    bool switching = false;

    dsp::DelayLine dryAlign[2], pad[2];
    dsp::Ramp dryGain;
    juce::SmoothedValue<float> norm;
    std::array<float, kControlBlock> tmpL {}, tmpR {}, accL {}, accR {}, bL {}, bR {};
};

} // namespace tc
