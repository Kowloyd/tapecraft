// MultiLayerTexture — up to four parallel texture layers. Each layer: activation, level, pan,
// width, time offset, pitch offset (delay-based shifter), texture density (allpass diffusion),
// feedback (saturated, bounded) and a bipolar filter (-1 low-pass ... 0 flat ... +1 high-pass).
#pragma once
#include "../../DSP/DspCore.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace tc::cinema
{

struct LayerParams
{
    bool on = false;
    float level = 0.7f, pan = 0.f, width = 0.8f, timeMs = 0.f, pitch = 0.f, density = 0.5f, feedback = 0.3f, filter = 0.f;
};

class MultiLayerTexture
{
public:
    static constexpr int kLayers = 4;

    void prepare (double sr)
    {
        fs = sr;
        for (auto& L : layers)
        {
            for (auto& d : L.dl) d.prepare ((int) (2.2 * sr));
            for (auto& p : L.shift) p.prepare (sr, 70.f);
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) L.ap[c][k].prepare ((int) (0.05 * sr));
            L.gain.prepare (sr, 0.05);
            L.timeSm.reset (sr, 0.4);
        }
        reset();
    }
    void reset()
    {
        for (auto& L : layers)
        {
            for (auto& d : L.dl) d.reset();
            for (auto& p : L.shift) p.reset();
            for (auto& c : L.ap) for (auto& a : c) a.reset();
            for (auto& f : L.filt) f.reset();
            L.fbL = L.fbR = 0.f;
            L.gain.setImmediate (0.f);
        }
    }

    // evo: 4 evolution signals; evoAmount scales how strongly they move time/pitch/filter.
    void setParams (const LayerParams* p, const float* evo, float evoAmount, float textureMacro) noexcept
    {
        for (int i = 0; i < kLayers; ++i)
        {
            auto& L = layers[(size_t) i];
            L.prm = p[i];
            const float e = evo[i] * evoAmount;
            L.gain.setTarget (p[i].on ? p[i].level : 0.f);
            L.timeSm.setTargetValue (dsp::clampf (p[i].timeMs * (1.f + 0.3f * e), 0.f, 2000.f));
            const float semis = p[i].pitch + e * 0.6f;
            for (auto& s : L.shift) s.setRatio (std::pow (2.f, semis / 12.f));
            const float dens = dsp::clampf (p[i].density * (0.5f + textureMacro), 0.f, 1.f);
            const double apMs[2][2] = { { 11.3 + 3.0 * i, 17.9 + 2.1 * i }, { 12.7 + 2.7 * i, 19.3 + 1.7 * i } };
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) L.ap[c][k].set ((float) (apMs[c][k] * 0.001 * fs), 0.72f * dens);
            const float f = dsp::clampf (p[i].filter + 0.4f * e, -1.f, 1.f);
            for (auto& fl : L.filt)
            {
                if (f < -0.01f)      fl.setCoefs (dsp::Biquad::LowPass, fs, 20000.0 * std::pow (0.01, (double) -f), 0.707);
                else if (f > 0.01f)  fl.setCoefs (dsp::Biquad::HighPass, fs, 20.0 * std::pow (250.0, (double) f), 0.707);
                else                 fl.setIdentity();
            }
            float gl, gr; dsp::panGains (p[i].pan, gl, gr);
            L.panL = gl; L.panR = gr;
        }
    }

    // Writes the summed layer output (wet only) into outL/outR.
    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        int active = 0;
        for (auto& L : layers) if (L.prm.on || L.gain.current() > 0.f) ++active;
        const float norm = 1.f / std::sqrt ((float) std::max (1, active));

        for (int s = 0; s < n; ++s) { outL[s] = 0.f; outR[s] = 0.f; }
        for (auto& L : layers)
        {
            if (! L.prm.on && L.gain.current() <= 0.f && ! L.gain.isRamping()) continue;
            const float fb = dsp::clampf (L.prm.feedback, 0.f, 0.9f);
            const float w = L.prm.width;
            for (int s = 0; s < n; ++s)
            {
                const float t = std::max (1.f, L.timeSm.getNextValue() * 0.001f * (float) fs);
                float l = L.dl[0].read (t), r = L.dl[1].read (t * 1.013f);
                l = L.shift[0].process (l);
                r = L.shift[1].process (r);
                l = L.ap[0][1].process (L.ap[0][0].process (l));
                r = L.ap[1][1].process (L.ap[1][0].process (r));
                l = L.filt[0].process (l);
                r = L.filt[1].process (r);
                L.fbL = dsp::fastTanh (l); L.fbR = dsp::fastTanh (r);
                L.dl[0].push (inL[s] + L.fbL * fb);
                L.dl[1].push (inR[s] + L.fbR * fb);

                const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * w;
                const float g = L.gain.next() * norm;
                outL[s] += (m + sd) * L.panL * g;
                outR[s] += (m - sd) * L.panR * g;
            }
        }
    }

private:
    struct Layer
    {
        LayerParams prm;
        dsp::DelayLine dl[2];
        dsp::PitchShifter shift[2];
        dsp::AllpassDelay ap[2][2];
        dsp::Biquad filt[2];
        dsp::Ramp gain;
        juce::SmoothedValue<float> timeSm;
        float fbL = 0.f, fbR = 0.f, panL = 1.f, panR = 1.f;
    };
    double fs = 48000.0;
    std::array<Layer, kLayers> layers;
};

} // namespace tc::cinema
