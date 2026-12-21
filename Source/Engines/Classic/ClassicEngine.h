// ENGINE 1 — CLASSIC: hybrid physical-model analog tape machine.
//
//  Input electronics -> Tape compression -> Record EQ (pre-emphasis, bias) -> [oversampled]
//  Jiles-Atherton magnetic tape model [/oversampled] -> Playback head (de-emphasis, head bump,
//  gap/spacing loss, LF loss) -> Transport (wow, flutter, drift, tape stop/start) -> Dropouts ->
//  Print-through -> Hiss / modulation noise / hum -> Crosstalk -> Output transformer -> Output gain
//  -> Dry/Wet (dry is latency-compensated).
#pragma once
#include "../EngineBase.h"
#include "../../DSP/TapeTransport.h"
#include "MagneticHysteresis.h"
#include "TapeProfiles.h"
#include <juce_dsp/juce_dsp.h>

namespace tc
{

class ClassicEngine : public EngineBase
{
public:
    void prepare (double sampleRate, int oversamplingIndex) override;
    void reset() override;
    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept override;
    int getLatencySamples() const noexcept override { return latency; }

    float getTransportSpeed() const noexcept { return transport.currentSpeed(); }

private:
    void updateParameters (const ParamValues& p) noexcept;

    double fs = 48000.0;
    int osIndex = 1, osFactor = 2, latency = 0;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;

    classic::MagneticHysteresis hyst[2];
    dsp::Biquad recShelf[2], recLow[2], playShelf[2], playLow[2];
    dsp::Biquad bump[2], bumpDip[2], gapLp[2], userLp[2], lfLoss[2], midColour[2];
    dsp::Biquad hissShape, printHp[2], xtalkHp[2];
    dsp::OnePoleHP hissHp;
    dsp::DCBlocker dcOut[2];
    dsp::TapeTransport transport;
    dsp::DelayLine dryDelay[2], printDelay[2];
    dsp::SmoothRandom wowRand, driftRand, flutterRand;
    dsp::Rng rng { 0xA800u };

    juce::SmoothedValue<float> recGain, outGain, mixAmt, hissGain, humGain, xtalkGain, printGain;

    // per-block derived values
    float compThresholdDb = -10.f, compRatio = 1.2f, compEnv = 0.f, compAtt = 0.f, compRel = 0.f;
    float transformerDrive = 0.1f, transformerAsym = 0.1f;
    float wowDepth = 0.f, flutterDepth = 0.f, instabDepth = 0.f, flutterHz = 10.f, wowHz = 0.6f;
    double wowPhase = 0.0, flutterPhase = 0.0, humPhase = 0.0;
    float humHz = 50.f, modNoiseAmt = 0.f;
    int printDelaySamples = 48000;
    bool fullTrack = false;

    // dropouts
    float dropoutProbPerSample = 0.f;
    int dropoutPos = 0, dropoutLen = 0;
    float dropoutDepth = 0.f;

    std::array<float, kControlBlock> modBuf {}, dryL {}, dryR {};
};

} // namespace tc
