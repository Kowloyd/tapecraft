// ENGINE 2 — EXPERIMENTAL: creative tape destruction & sound manipulation.
//
//  in -> Degradation -> Magnetic Instability -> CORE (mode) -> Tape Loop / Freeze / Reverse
//     -> Spectral processor (optional) -> Magnetic Feedback -> Tape Stop/Start -> output gain -> dry/wet
//  CORE per mode:  Granular = GranularProcessor, Glitch = GlitchSlicer,
//                  Degrade = full-intensity crusher in Degradation, Feedback = feedback loop up to 1.05x.
//  Mode changes crossfade between the previous and the new core (no clicks).
//  Latency: the instability tape delay (8 ms) and the tape-stop transport (1 ms) always run and are
//  reported; the internal dry path is compensated. Low Latency Mode removes both modules (0 latency).
#pragma once
#include "../EngineBase.h"
#include "../../Core/SharedState.h"
#include "../../DSP/SpectralEngine.h"
#include "../../DSP/TapeTransport.h"
#include "TapeDegradation.h"
#include "MagneticInstability.h"
#include "GranularProcessor.h"
#include "GlitchSlicer.h"
#include "TapeLooper.h"
#include "MagneticFeedback.h"

namespace tc
{

class ExperimentalEngine : public EngineBase
{
public:
    void setSharedState (SharedState* s) noexcept { shared = s; }
    void setLowLatency (bool b) noexcept { lowLatency = b; }   // call before prepare()
    int getLatencySamples() const noexcept override { return latency; }
    void prepare (double sampleRate, int oversamplingIndex) override;
    void reset() override;
    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept override;

private:
    void runCore (int mode, float* L, float* R, int n, const ProcessContext& ctx) noexcept;

    double fs = 48000.0;
    SharedState* shared = nullptr;
    exp::TapeDegradation degradation;
    exp::MagneticInstability instability;
    exp::GranularProcessor granular;
    exp::GlitchSlicer glitch;
    exp::TapeLooper looper;
    exp::MagneticFeedback feedback;
    dsp::SpectralEngine spectral;
    dsp::TapeTransport tapeStop;

    bool lowLatency = false, spectralWasActive = false;
    int latency = 0;
    dsp::DelayLine dryDelay[2];
    int currentMode = 0, previousMode = 0;
    dsp::Ramp modeXfade;
    juce::SmoothedValue<float> outGain, mixAmt, specMix;
    std::array<float, kControlBlock> dryL {}, dryR {}, tmpL {}, tmpR {}, prvL {}, prvR {};
};

} // namespace tc
