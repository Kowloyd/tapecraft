// Master SPATIAL (shared send bus): Stereo Width, Micro Shift, Haas, Stereo Diffusion,
// Stereo Movement, Spatial Depth. Mono-compatibility: the side signal is high-passed below
// "Mono Below" so the low end of the return is always mono (phase-safe in mono fold-down).
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"

namespace tc
{

class SpatialFX
{
public:
    enum Mode { Width, MicroShift, Haas, Diffusion, Movement, Depth };

    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dl) d.prepare ((int) (0.06 * sr));
        for (auto& p : shift) p.prepare (sr, 40.f);
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) ap[c][k].prepare ((int) (0.03 * sr));
        lfo.prepare (sr, 6060u); lfo.setShape (dsp::LFO::Sine);
        reset();
    }
    void reset()
    {
        for (auto& d : dl) d.reset();
        for (auto& p : shift) p.reset();
        for (auto& c : ap) for (auto& a : c) a.reset();
        sideHp.reset(); for (auto& f : depthLp) f.reset();
        lfo.reset();
    }

    void update (const ParamValues& p) noexcept
    {
        mode = p.choice (SPC_MODE);
        widthAmt = p[SPC_WIDTH] / 5.f;                  // 0..2 (5 = unity)
        depth = p[SPC_DEPTH] / 10.f;
        const float cents = p[SPC_SHIFT];
        shift[0].setRatio (std::pow (2.f, cents / 1200.f));
        shift[1].setRatio (std::pow (2.f, -cents / 1200.f));
        haas = p[SPC_HAAS] * 0.001f * (float) fs;
        lfo.setRateHz (p[SPC_RATE]);
        sideHp.setCoefs (dsp::Biquad::HighPass, fs, p[SPC_MONOLOW], 0.707);
        for (auto& f : depthLp) f.setCoefs (dsp::Biquad::LowPass, fs, 18000.0 - 14000.0 * depth, 0.707);
        const double apMs[2][4] = { { 1.3, 2.9, 4.7, 7.1 }, { 1.7, 3.3, 5.3, 6.7 } };
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) ap[c][k].set ((float) (apMs[c][k] * 0.001 * fs), 0.5f + 0.2f * depth);
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float l = inL[i], r = inR[i];
            dl[0].push (l); dl[1].push (r);
            switch (mode)
            {
                case MicroShift:
                    l = shift[0].process (dl[0].read (7.f * 0.001f * (float) fs) );
                    r = shift[1].process (dl[1].read (13.f * 0.001f * (float) fs));
                    break;
                case Haas:
                    r = haas >= 1.f ? dl[1].read (haas) : r;
                    break;
                case Diffusion:
                    for (int k = 0; k < 4; ++k) { l = ap[0][k].process (l); r = ap[1][k].process (r); }
                    break;
                case Movement:
                {
                    const float t = lfo.next() * widthAmt * 0.5f;
                    float gl, gr; dsp::panGains (dsp::clampf (t, -1.f, 1.f), gl, gr);
                    const float m = 0.5f * (l + r);
                    l = (l * 0.5f + m * 0.5f) * gl; r = (r * 0.5f + m * 0.5f) * gr;
                    break;
                }
                case Depth:
                {
                    const float er = 0.35f * depth;
                    l = depthLp[0].process (l * (1.f - 0.5f * depth) + er * dl[1].read (17.f * 0.001f * (float) fs));
                    r = depthLp[1].process (r * (1.f - 0.5f * depth) + er * dl[0].read (23.f * 0.001f * (float) fs));
                    break;
                }
                default: break;
            }
            // width + mono-safe low end
            const float m = 0.5f * (l + r);
            float s = 0.5f * (l - r) * (mode == Movement ? 1.f : widthAmt);
            s = sideHp.process (s);
            outL[i] = dsp::sanitize (m + s);
            outR[i] = dsp::sanitize (m - s);
        }
    }

private:
    double fs = 48000.0;
    int mode = Width;
    float widthAmt = 1.2f, depth = 0.4f, haas = 500.f;
    dsp::DelayLine dl[2];
    dsp::PitchShifter shift[2];
    dsp::AllpassDelay ap[2][4];
    dsp::Biquad sideHp, depthLp[2];
    dsp::LFO lfo;
};

} // namespace tc
