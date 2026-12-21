// TimeEvolution — slow, evolving modulation generator for long cinematic transitions.
// Four decorrelated outputs (bipolar) built from: shaped LFO (sine/triangle/smooth random/chaos),
// randomness, input envelope, tempo sync (1..32 bars per cycle), a duration ramp (evolution grows
// in over N seconds after start/transport start) and morphing (coherent <-> spread phases).
#pragma once
#include "../../DSP/DspCore.h"
#include "../../Core/ProcessContext.h"

namespace tc::cinema
{

struct EvolutionParams
{
    float depth = 0.4f, rate = 0.1f, randomness = 0.3f, envelope = 0.2f, durationSec = 8.f, morph = 0.3f;
    int shape = 2;
    bool sync = false;
    int syncBarsIdx = 2;
};

class TimeEvolution
{
public:
    static constexpr int kOutputs = 4;

    void prepare (double sr)
    {
        fs = sr;
        for (int i = 0; i < kOutputs; ++i) rnd[i].prepare (sr, 4000u + (uint32_t) i * 97u);
        chaos.prepare (sr, 9001u);
        chaos.setShape (dsp::LFO::Chaos);
        env.setTimes (sr, 200.0, 3000.0);
        reset();
    }
    void reset() { phase = 0.0; ramp = 0.0; env.reset(); outs.fill (0.f); }
    void restartRamp() noexcept { ramp = 0.0; }
    void setParams (const EvolutionParams& p) noexcept { prm = p; }

    // Advances by n samples; `inputLevel` is the block peak of the engine input.
    void advance (int n, float inputLevel, const ProcessContext& ctx) noexcept
    {
        static const double bars[] = { 1, 2, 4, 8, 16, 32 };
        double hz = prm.rate;
        if (prm.sync)
        {
            const double cycleBeats = 4.0 * bars[juce::jlimit (0, 5, prm.syncBarsIdx)];
            hz = ctx.sampleRate / (cycleBeats * ctx.samplesPerBeat());
            if (ctx.isPlaying && ctx.ppqValid)
                phase = std::fmod (ctx.ppq / cycleBeats, 1.0);
        }
        if (ctx.transportJustStarted) ramp = 0.0;

        phase += hz * n / fs;
        phase -= std::floor (phase);
        const double rampInc = prm.durationSec <= 0.01f ? 1.0 : (double) n / (prm.durationSec * fs);
        ramp = std::min (1.0, ramp + rampInc);

        for (int s = 0; s < n; ++s) env.process (inputLevel);
        for (int i = 0; i < kOutputs; ++i) rnd[i].setRate (hz * 1.7 + 0.02);
        chaos.setRateHz (hz * 2.0);
        const float ch = chaos.advance (n);

        const float spread = prm.morph;                    // 0 = coherent, 1 = quadrature spread
        for (int i = 0; i < kOutputs; ++i)
        {
            const double ph = phase + spread * 0.25 * i;
            float v;
            switch (prm.shape)
            {
                case 0:  v = (float) std::sin (dsp::kTwoPi * ph); break;
                case 1:  { const double p = ph - std::floor (ph); v = (float) (p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p); break; }
                case 3:  v = ch * (i % 2 ? -1.f : 1.f); break;
                default: v = rnd[i].advance (n); break;
            }
            const float r = rnd[(i + 1) % kOutputs].advance (0);
            v = v * (1.f - prm.randomness) + r * prm.randomness;
            v += prm.envelope * (env.value() * 4.f - 0.5f);
            outs[(size_t) i] = dsp::clampf (v, -1.f, 1.f) * prm.depth * (float) ramp;
        }
    }

    float out (int i) const noexcept { return outs[(size_t) (i & 3)]; }
    float rampValue() const noexcept { return (float) ramp; }

private:
    double fs = 48000.0, phase = 0.0, ramp = 0.0;
    EvolutionParams prm;
    dsp::SmoothRandom rnd[kOutputs];
    dsp::LFO chaos;
    dsp::EnvelopeFollower env;
    std::array<float, kOutputs> outs {};
};

} // namespace tc::cinema
