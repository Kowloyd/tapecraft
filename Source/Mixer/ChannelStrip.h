// ChannelStrip — per-engine mixer channel: activation crossfade, input gain, width (M/S),
// pan (equal-power balance), level fader, mute/solo gain, sends (pre/post fader) and metering.
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"
#include "../Core/SharedState.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace tc
{

struct SendBuses
{
    static constexpr int kNumBuses = 4;   // Reverb, Delay, Modulation, Spatial
    std::array<std::array<float, kControlBlock>, kNumBuses> L {}, R {};
    void clear (int n) noexcept
    {
        for (int b = 0; b < kNumBuses; ++b)
        {
            std::fill (L[(size_t) b].begin(), L[(size_t) b].begin() + n, 0.f);
            std::fill (R[(size_t) b].begin(), R[(size_t) b].begin() + n, 0.f);
        }
    }
};

class ChannelStrip
{
public:
    void prepare (double sr)
    {
        for (auto* s : { &inGain, &level, &panL, &panR, &width, &audible })
            s->reset (sr, 0.03);
        for (auto& s : sends) s.reset (sr, 0.03);
        audible.setCurrentAndTargetValue (1.f);
    }

    // Updates targets from the effective parameters. audibleTarget = mute/solo result.
    void update (const ParamValues& p, const EngineParamSet& ids, bool audibleTarget) noexcept
    {
        inGain.setTargetValue (dsp::dbToGain (p[ids.input]));
        level.setTargetValue (p[ids.level] <= -59.9f ? 0.f : dsp::dbToGain (p[ids.level]));
        float gl, gr;
        dsp::panGains (p[ids.pan], gl, gr);
        panL.setTargetValue (gl);
        panR.setTargetValue (gr);
        width.setTargetValue (p[ids.width] * 0.01f);
        audible.setTargetValue (audibleTarget ? 1.f : 0.f);
        const float master = p.flag (ids.sndOn) ? p[ids.sndMaster] : 0.f;
        const int sid[4] = { ids.sndRev, ids.sndDly, ids.sndMod, ids.sndSpc };
        for (int b = 0; b < 4; ++b) sends[(size_t) b].setTargetValue (p[sid[b]] * master);
        preFader = p.flag (ids.sndPre);
    }

    void applyInputGain (float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i) { const float g = inGain.getNextValue(); L[i] *= g; R[i] *= g; }
    }

    // In-place: width -> (pre sends) -> level/pan -> (post sends). `activeGain` = engine on/off ramp.
    void process (float* L, float* R, int n, const float* activeGain, SendBuses& buses, StereoMeter* meter, float rmsCoef) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float w = width.getNextValue();
            const float a = activeGain[i] * audible.getNextValue();
            const float m = 0.5f * (L[i] + R[i]);
            const float s = 0.5f * (L[i] - R[i]) * w;
            float l = (m + s) * a, r = (m - s) * a;

            float sg[4];
            for (int b = 0; b < 4; ++b) sg[b] = sends[(size_t) b].getNextValue();
            if (preFader)
                for (int b = 0; b < 4; ++b) { buses.L[(size_t) b][(size_t) i] += l * sg[b]; buses.R[(size_t) b][(size_t) i] += r * sg[b]; }

            const float lv = level.getNextValue();
            l *= lv * panL.getNextValue();
            r *= lv * panR.getNextValue();

            if (! preFader)
                for (int b = 0; b < 4; ++b) { buses.L[(size_t) b][(size_t) i] += l * sg[b]; buses.R[(size_t) b][(size_t) i] += r * sg[b]; }

            L[i] = l; R[i] = r;
        }
        if (meter != nullptr) meter->push (L, R, n, rmsCoef);
    }

    // Serial-mode variant: no mute/solo gain (handled as bypass by the router), no send-side activation.
    void processSerial (float* L, float* R, int n, SendBuses& buses, StereoMeter* meter, float rmsCoef, const float* activeGain) noexcept
    {
        audible.setCurrentAndTargetValue (1.f);
        process (L, R, n, activeGain, buses, meter, rmsCoef);
    }

private:
    juce::SmoothedValue<float> inGain, level, panL, panR, width, audible;
    std::array<juce::SmoothedValue<float>, 4> sends;
    bool preFader = false;
};

} // namespace tc
