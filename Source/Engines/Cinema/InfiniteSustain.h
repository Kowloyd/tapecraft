// InfiniteSustain — long-delay, 4-line Hadamard feedback network for controlled infinite textures.
//  * Sustain feedback 0..1 (1 = infinite), Freeze (input gated, loop gain = 1)
//  * Texture density (allpass diffusion in every line), spectral decay (loop damping),
//    harmonic movement (slow delay modulation -> drifting partials)
//  * Safety: loop RMS governor, tanh ceiling, DC blocking => stable for hours.
#pragma once
#include "../../DSP/DspCore.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace tc::cinema
{

struct SustainParams
{
    float feedback = 0.85f, density = 0.5f, decay = 0.3f, movement = 0.2f, size = 1.f;
    bool freeze = false;
};

class InfiniteSustain
{
public:
    static constexpr int N = 4;

    void prepare (double sr)
    {
        fs = sr;
        for (int i = 0; i < N; ++i)
        {
            lines[i].prepare ((int) (kMs[i] * 0.001 * 1.6 * sr) + 512);
            ap[i].prepare ((int) (0.06 * sr));
            mod[i].prepare (sr, 55u + (uint32_t) i * 13u);
            dc[i].prepare (sr);
            curLen[i] = len[i] = (float) (kMs[i] * 0.001 * sr);
        }
        inGate.prepare (sr, 0.08);
        inGate.setImmediate (1.f);
        fbSm.reset (sr, 0.1);
        env.setTimes (sr, 20.0, 800.0);
        reset();
    }
    void reset()
    {
        for (int i = 0; i < N; ++i) { lines[i].reset(); ap[i].reset(); damp[i].reset(); dc[i].reset(); }
        env.reset();
    }

    void setParams (const SustainParams& p) noexcept
    {
        prm = p;
        inGate.setTarget (p.freeze ? 0.f : 1.f);
        fbSm.setTargetValue (p.freeze ? 1.f : dsp::clampf (p.feedback, 0.f, 1.f));
        const double dampHz = 20000.0 * std::pow (0.05, (double) dsp::clampf (p.decay, 0.f, 1.f));
        for (int i = 0; i < N; ++i)
        {
            damp[i].setCutoff (fs, p.freeze ? 20000.0 : dampHz);
            ap[i].set ((float) ((7.0 + 5.3 * i) * 0.001 * fs), 0.75f * dsp::clampf (p.density, 0.f, 1.f));
            mod[i].setRate (0.05 + 0.03 * i + p.movement * 0.25);
            len[i] = (float) (kMs[i] * 0.001 * dsp::clampf (p.size, 0.4f, 1.5f) * fs);
        }
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const float movSamples = prm.movement * 0.004f * (float) fs;
        for (int s = 0; s < n; ++s)
        {
            const float g = inGate.next();
            const float fb = fbSm.getNextValue();
            const float xl = inL[s] * g * 0.5f, xr = inR[s] * g * 0.5f;

            float o[N];
            for (int i = 0; i < N; ++i)
            {
                curLen[i] += (len[i] - curLen[i]) * 0.0002f;
                o[i] = damp[i].process (lines[i].read (curLen[i] + mod[i].next() * movSamples + movSamples + 2.f));
            }
            // normalized Hadamard 4x4
            const float h0 = 0.5f * (o[0] + o[1] + o[2] + o[3]);
            const float h1 = 0.5f * (o[0] - o[1] + o[2] - o[3]);
            const float h2 = 0.5f * (o[0] + o[1] - o[2] - o[3]);
            const float h3 = 0.5f * (o[0] - o[1] - o[2] + o[3]);
            const float h[N] = { h0, h1, h2, h3 };

            const float lvl = env.process (std::max (std::abs (o[0]), std::abs (o[1])));
            const float gov = lvl > 0.6f ? 0.6f / lvl : 1.f;

            for (int i = 0; i < N; ++i)
            {
                float v = ap[i].process (h[i] * fb * gov) + ((i & 1) ? xr : xl);
                v = dc[i].process (1.2f * dsp::fastTanh (v * (1.f / 1.2f)));
                lines[i].push (v);
            }
            outL[s] = dsp::sanitize ((o[0] + o[2]) * 0.7f);
            outR[s] = dsp::sanitize ((o[1] + o[3]) * 0.7f);
        }
    }

private:
    static constexpr double kMs[N] = { 1370.0, 1630.0, 1910.0, 2270.0 };
    double fs = 48000.0;
    SustainParams prm;
    dsp::DelayLine lines[N];
    dsp::AllpassDelay ap[N];
    dsp::OnePoleLP damp[N];
    dsp::SmoothRandom mod[N];
    dsp::DCBlocker dc[N];
    dsp::Ramp inGate;
    dsp::EnvelopeFollower env;
    juce::SmoothedValue<float> fbSm;
    float len[N] {}, curLen[N] {};
};

} // namespace tc::cinema
