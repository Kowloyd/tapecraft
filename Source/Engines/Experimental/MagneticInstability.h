// MagneticInstability — creative pitch/speed instability on a modulated tape delay:
// wow, flutter, drift, random speed, LFO (6 shapes, tempo sync), mechanical resonance
// (noise-excited resonator), irregularity (rate jitter), tape oscillation (amplitude).
#pragma once
#include "../../DSP/DspCore.h"
#include "../../Core/ProcessContext.h"

namespace tc::exp
{

struct InstabilityParams
{
    float wow = 0, flutter = 0, drift = 0, randomSpeed = 0, oscillation = 0, resonance = 0;
    float pitchInstability = 1, irregularity = 0;
    int lfoShape = 0;          // Sine|Triangle|Square|Random|S&H|Chaos
    float lfoRate = 0.5f, lfoDepth = 0;
    bool lfoSync = false;
    int lfoDiv = 4;
};

class MagneticInstability
{
public:
    static constexpr float kBaseMs = 8.f;
    static constexpr float kMaxDevMs = 7.f;

    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dl) d.prepare ((int) ((kBaseMs + kMaxDevMs + 2.f) * 0.001f * sr) + 8);
        lfo.prepare (sr, 777u);
        driftR.prepare (sr, 31u);   driftR.setRate (0.15);
        speedR.prepare (sr, 41u);   speedR.setRate (2.0);
        irrR.prepare (sr, 53u);     irrR.setRate (0.5);
        resonator.setParams (sr, 17.0, 8.0);
        reset();
    }
    void reset()
    {
        for (auto& d : dl) d.reset();
        lfo.reset(); resonator.reset();
        wowPh = flutPh = 0.0;
    }

    void setParams (const InstabilityParams& p) noexcept
    {
        prm = p;
        static const int shapeMap[] = { dsp::LFO::Sine, dsp::LFO::Triangle, dsp::LFO::Square, dsp::LFO::Random, dsp::LFO::SampleHold, dsp::LFO::Chaos };
        lfo.setShape (shapeMap[juce::jlimit (0, 5, p.lfoShape)]);
    }

    // Constant latency of this module (the modulated tape delay always runs, so enabling
    // modulation never causes a jump in delay).
    int latencySamples() const noexcept { return (int) std::lround (kBaseMs * 0.001f * (float) fs); }

    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
    {
        if (prm.lfoSync)
        {
            const double beats = divisionBeats (prm.lfoDiv);
            if (ctx.isPlaying && ctx.ppqValid) lfo.setPhase (ctx.ppq / beats);
            lfo.setRateHz (ctx.divisionHz (prm.lfoDiv));
        }
        const float base = (float) latencySamples();
        const float maxDev = kMaxDevMs * 0.001f * (float) fs;
        const float msToS = 0.001f * (float) fs;
        const float scale = prm.pitchInstability;

        for (int i = 0; i < n; ++i)
        {
            const float irr = 1.f + prm.irregularity * 0.8f * irrR.next();
            if (! prm.lfoSync) lfo.setRateHz (prm.lfoRate * irr);
            wowPh += 0.7 * irr / fs;   if (wowPh >= 1.0) wowPh -= 1.0;
            flutPh += 9.0 * irr / fs;  if (flutPh >= 1.0) flutPh -= 1.0;

            const float lv = lfo.next();
            const float res = resonator.process (rng.bip()).bp;

            float dev = prm.wow * (float) std::sin (dsp::kTwoPi * wowPh) * 3.f
                      + prm.flutter * (float) std::sin (dsp::kTwoPi * flutPh) * 0.4f
                      + prm.drift * driftR.next() * 3.f
                      + prm.randomSpeed * speedR.next() * 1.5f
                      + prm.lfoDepth * lv * 3.5f
                      + prm.resonance * res * 3.f;
            dev = dsp::clampf (dev * scale * msToS, -maxDev, maxDev);

            dl[0].push (L[i]);
            dl[1].push (R[i]);
            float l = dl[0].read (base + dev);
            float r = dl[1].read (base + dev);
            if (prm.oscillation > 0.f)
            {
                const float g = 1.f - prm.oscillation * 0.5f * (0.5f + 0.5f * lv);
                l *= g; r *= g;
            }
            L[i] = l; R[i] = r;
        }
    }

private:
    double fs = 48000.0, wowPh = 0.0, flutPh = 0.0;
    InstabilityParams prm;
    dsp::DelayLine dl[2];
    dsp::LFO lfo;
    dsp::SmoothRandom driftR, speedR, irrR;
    dsp::SVF resonator;
    dsp::Rng rng { 0x1337u };
};

} // namespace tc::exp
