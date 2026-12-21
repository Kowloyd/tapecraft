// ModMatrix — global modulation system (control rate = kControlBlock samples).
// Sources: LFO 1, LFO 2 (7 shapes, tempo sync), smooth Random, Sample & Hold, Envelope Follower
// (engine mix output), Input Follower (plugin input), Tempo Ramp (1 bar), MIDI CC.
// 8 slots, each: On, Source, Destination, Amount (bipolar), Polarity (bipolar/unipolar), CC number.
// Output: normalized offsets per parameter, consumed by ParamBridge::update().
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"
#include "../Core/SharedState.h"
#include "../Core/ParamBridge.h"

namespace tc
{

class ModMatrix
{
public:
    static constexpr int kNumSources = 8;

    void prepare (double sr);
    void reset();

    // raw: un-morphed parameter access (mod-matrix parameters are never morphed).
    void process (const ParamBridge& raw, const ProcessContext& ctx, float inputPeak, float mixPeak,
                  const std::array<std::atomic<float>, 128>& ccValues, float* offsets, int n,
                  SharedState* shared) noexcept;

    bool anyActive() const noexcept { return active; }

private:
    double fs = 48000.0;
    dsp::LFO lfo1, lfo2;
    dsp::SmoothRandom rnd;
    dsp::Rng shRng { 0x5A5Au };
    double shPhase = 0.0;
    float shValue = 0.f;
    float envIn = 0.f, envMix = 0.f;
    bool active = false;
    std::array<int, kNumParams> touched {};
    int touchedCount = 0;
};

} // namespace tc
