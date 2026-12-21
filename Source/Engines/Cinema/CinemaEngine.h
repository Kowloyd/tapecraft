// ENGINE 3 — TAPE CINEMA: cinematic texture & spatial sound design.
//
//  in -> GENERATOR (mode) -> Cinematic Space (FDN: ER + late, pre-delay, depth, field) -> Movement
//     -> output gain -> dry/wet
//  GENERATOR per mode (only the selected one runs; switching crossfades over 60 ms):
//     Atmosphere : Multi-Layer Texture (4 layers)
//     Infinite   : Infinite Sustain network
//     Evolve     : Multi-Layer Texture with Time Evolution routed at 3x depth to time/pitch/filter
//     Spectral   : Spectral Atmosphere (phase vocoder freeze / evolution / diffusion / stretch / movement)
//  Time Evolution modulates the space (size, damping, modulation) in every mode.
#pragma once
#include "../EngineBase.h"
#include "../../Core/SharedState.h"
#include "../../DSP/FDNReverb.h"
#include "../../DSP/SpectralEngine.h"
#include "MultiLayerTexture.h"
#include "InfiniteSustain.h"
#include "TimeEvolution.h"

namespace tc
{

class CinemaEngine : public EngineBase
{
public:
    void setSharedState (SharedState* s) noexcept { shared = s; }
    void prepare (double sampleRate, int oversamplingIndex) override;
    void reset() override;
    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept override;

private:
    void runGenerator (int mode, const float* inL, const float* inR, float* outL, float* outR, int n) noexcept;
    void resetGenerator (int mode);

    double fs = 48000.0;
    SharedState* shared = nullptr;
    cinema::MultiLayerTexture layers;
    cinema::InfiniteSustain sustain;
    cinema::TimeEvolution evolution;
    dsp::SpectralEngine spectral;
    dsp::FDNReverb space;

    int currentMode = 0, previousMode = 0;
    dsp::Ramp modeXfade;
    juce::SmoothedValue<float> outGain, mixAmt, spaceAmt, genBlend;
    dsp::LFO motionLfo;
    float sustainAmt = 0.7f, specAmt = 0.8f;

    std::array<float, kControlBlock> dryL {}, dryR {}, gL {}, gR {}, pL {}, pR {}, sL {}, sR {}, mono {};
};

} // namespace tc
