// Master MODULATION (shared send bus): Chorus, Ensemble, Flanger, Phaser, Dimension, Stereo Modulation.
// Comb-type effects (flanger, phaser, dimension) include their own direct component so the return
// carries the complete effect.
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"

namespace tc
{

class ModulationFX
{
public:
    enum Mode { Chorus, Ensemble, Flanger, Phaser, Dimension, StereoMod };

    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dl) d.prepare ((int) (0.05 * sr));
        lfo.prepare (sr, 8080u);
        vib.prepare (sr, 8181u);
        reset();
    }
    void reset()
    {
        for (auto& d : dl) d.reset();
        for (auto& c : apState) for (auto& s : c) s = 0.f;
        fbL = fbR = 0.f;
        lfo.reset(); vib.reset();
    }

    void update (const ParamValues& p, const ProcessContext& ctx) noexcept
    {
        mode = p.choice (MOD_MODE);
        double hz = p[MOD_RATE];
        if (p.flag (MOD_SYNC))
        {
            const int div = p.choice (MOD_DIV);
            hz = ctx.divisionHz (div);
            if (ctx.isPlaying && ctx.ppqValid) lfo.setPhase (ctx.ppq / divisionBeats (div));
        }
        lfo.setShape (mode == Dimension ? dsp::LFO::Triangle : dsp::LFO::Sine);
        lfo.setRateHz (hz);
        vib.setShape (dsp::LFO::Sine);
        vib.setRateHz (6.2);
        depth = p[MOD_DEPTH];
        fb = p[MOD_FB];
        phaseOff = p[MOD_PHASE] / 360.f;
        width = p[MOD_WIDTH];
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const float ms = 0.001f * (float) fs;
        for (int i = 0; i < n; ++i)
        {
            lfo.next();
            vib.next();
            const double ph = lfo.getPhase();
            auto lfoAt = [&] (double off) { return (float) std::sin (dsp::kTwoPi * (ph + off)); };
            const float xl = inL[i], xr = inR[i];
            float yl = 0.f, yr = 0.f;

            switch (mode)
            {
                case Chorus:
                {
                    dl[0].push (xl + fbL * fb * 0.5f); dl[1].push (xr + fbR * fb * 0.5f);
                    const float dlL = (7.f + 5.f * depth * lfoAt (0.0)) * ms;
                    const float dlR = (7.f + 5.f * depth * lfoAt (phaseOff)) * ms;
                    yl = dl[0].read (dlL); yr = dl[1].read (dlR);
                    fbL = yl; fbR = yr;
                    break;
                }
                case Ensemble:
                {
                    dl[0].push (xl); dl[1].push (xr);
                    for (int v = 0; v < 3; ++v)
                    {
                        const float off = (float) v / 3.f;
                        const float d = (10.f + 3.f * depth * lfoAt (off) + 0.25f * depth * vib.value()) * ms;
                        const float a = dl[0].read (d), b = dl[1].read (d * 1.07f);
                        float gl, gr; dsp::panGains ((v - 1) * 0.8f, gl, gr);
                        yl += a * gl * 0.45f; yr += b * gr * 0.45f;
                    }
                    break;
                }
                case Flanger:
                {
                    dl[0].push (xl + fbL * fb); dl[1].push (xr + fbR * fb);
                    const float dlL = (0.5f + 4.f * depth * (0.5f + 0.5f * lfoAt (0.0))) * ms;
                    const float dlR = (0.5f + 4.f * depth * (0.5f + 0.5f * lfoAt (phaseOff))) * ms;
                    const float a = dl[0].read (std::max (1.f, dlL)), b = dl[1].read (std::max (1.f, dlR));
                    fbL = dsp::fastTanh (a); fbR = dsp::fastTanh (b);
                    yl = 0.5f * (xl + a); yr = 0.5f * (xr + b);
                    break;
                }
                case Phaser:
                {
                    const float mL = 0.5f + 0.5f * lfoAt (0.0), mR = 0.5f + 0.5f * lfoAt (phaseOff);
                    yl = 0.5f * (xl + phaserChain (0, xl + fbL * fb, mL));
                    yr = 0.5f * (xr + phaserChain (1, xr + fbR * fb, mR));
                    break;
                }
                case Dimension:
                {
                    dl[0].push (xl); dl[1].push (xr);
                    const float t = lfoAt (0.0);
                    const float dA = (3.2f + 1.6f * depth * t) * ms, dB = (3.2f - 1.6f * depth * t) * ms;
                    const float a = dl[0].read (dA), b = dl[1].read (dB);
                    yl = xl + 0.6f * a - 0.25f * b;
                    yr = xr + 0.6f * b - 0.25f * a;
                    yl *= 0.7f; yr *= 0.7f;
                    break;
                }
                default: // Stereo Modulation: auto-pan + subtle pitch motion
                {
                    dl[0].push (xl); dl[1].push (xr);
                    const float t = lfoAt (0.0);
                    const float d = (5.f + 2.f * depth * lfoAt (phaseOff)) * ms;
                    const float a = dl[0].read (d), b = dl[1].read (d);
                    float gl, gr; dsp::panGains (t * depth, gl, gr);
                    yl = a * gl; yr = b * gr;
                    break;
                }
            }
            if (mode == Phaser) { fbL = yl; fbR = yr; }

            const float m = 0.5f * (yl + yr), s = 0.5f * (yl - yr) * (0.2f + 1.3f * width);
            outL[i] = dsp::sanitize (m + s);
            outR[i] = dsp::sanitize (m - s);
        }
    }

private:
    float phaserChain (int c, float x, float m) noexcept
    {
        const double hz = 200.0 * std::pow (30.0, (double) (m * depth + (1.f - depth) * 0.3f));
        const float g = (float) std::tan (dsp::kPi * std::min (hz, fs * 0.45) / fs);
        const float a = (g - 1.f) / (g + 1.f);
        float y = x;
        for (int k = 0; k < 6; ++k)
        {
            const float v = y;
            const float out = a * v + apState[c][k];
            apState[c][k] = v - a * out;
            y = out;
        }
        return y;
    }

    double fs = 48000.0;
    int mode = Chorus;
    float depth = 0.5f, fb = 0.f, phaseOff = 0.25f, width = 1.f, fbL = 0.f, fbR = 0.f;
    dsp::DelayLine dl[2];
    dsp::LFO lfo, vib;
    float apState[2][6] {};
};

} // namespace tc
