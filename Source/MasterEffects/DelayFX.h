// Master DELAY (shared send bus): Tape Echo, Analog, Digital, Ping Pong, Stereo, Multi-Tap, Diffusion.
// Feedback path: low cut, high cut, tone tilt, mode colour, saturation, optional diffusion; bounded by tanh.
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace tc
{

class DelayFX
{
public:
    enum Mode { TapeEcho, Analog, Digital, PingPong, Stereo, MultiTap, Diffusion };

    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dl) d.prepare ((int) (4.2 * sr));
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 3; ++k) ap[c][k].prepare ((int) (0.05 * sr));
        wow.prepare (sr, 3131u); wow.setRate (0.6);
        flutter.prepare (sr, 3737u); flutter.setRate (7.0);
        timeL.reset (sr, 0.15); timeR.reset (sr, 0.15);
        reset();
    }
    void reset()
    {
        for (auto& d : dl) d.reset();
        for (auto& c : ap) for (auto& a : c) a.reset();
        for (auto& c : filt) for (auto& f : c) f.reset();
        fbL = fbR = 0.f;
    }

    void update (const ParamValues& p, const ProcessContext& ctx) noexcept
    {
        mode = p.choice (DLY_MODE);
        double ms = p.flag (DLY_SYNC) ? ctx.divisionSamples (p.choice (DLY_DIV)) * 1000.0 / fs : p[DLY_TIME];
        ms = juce::jlimit (1.0, 4000.0, ms);
        const float spread = p[DLY_SPREAD];
        timeL.setTargetValue ((float) ms);
        timeR.setTargetValue ((float) (mode == Stereo ? ms * (1.0 + 0.5 * spread) : ms));
        feedback = juce::jlimit (0.f, 0.98f, p[DLY_FB]);
        pingpong = p.flag (DLY_PINGPONG) || mode == PingPong;
        sat = p[DLY_SAT] + (mode == TapeEcho ? 0.3f : (mode == Analog ? 0.2f : 0.f));
        modAmt = p[DLY_MOD] + (mode == TapeEcho ? 0.15f : (mode == Analog ? 0.05f : 0.f));
        width = 0.3f + 0.7f * spread;

        double hi = p[DLY_HICUT], lo = p[DLY_LOWCUT];
        if (mode == Analog) hi = std::min (hi, 4200.0);
        if (mode == TapeEcho) hi = std::min (hi, 7500.0);
        const float tone = p[DLY_TONE];
        for (int c = 0; c < 2; ++c)
        {
            filt[c][0].setCoefs (dsp::Biquad::HighPass, fs, lo, 0.707);
            filt[c][1].setCoefs (dsp::Biquad::LowPass, fs, hi, 0.707);
            filt[c][2].setCoefs (dsp::Biquad::HighShelf, fs, 2500.0, 0.6, tone * 6.0);
        }
        const double apMs[2][3] = { { 4.1, 7.7, 13.1 }, { 4.9, 8.3, 12.3 } };
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 3; ++k) ap[c][k].set ((float) (apMs[c][k] * 0.001 * fs), 0.6f);
    }

    // Wet-only stereo output.
    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const float drive = 1.f + sat * 3.f;
        for (int i = 0; i < n; ++i)
        {
            const float mod = modAmt * (wow.next() * 0.0025f + flutter.next() * 0.0004f) * (float) fs;
            const float tl = std::max (2.f, timeL.getNextValue() * 0.001f * (float) fs + mod);
            const float tr = std::max (2.f, timeR.getNextValue() * 0.001f * (float) fs + mod * 0.8f);
            float yl = dl[0].read (tl), yr = dl[1].read (tr);

            if (mode == MultiTap)
            {
                yl = yl + 0.7f * dl[1].read (tl * 0.75f) + 0.5f * dl[0].read (tl * 0.5f);
                yr = yr + 0.7f * dl[0].read (tr * 0.75f) + 0.35f * dl[1].read (tr * 0.25f);
                yl *= 0.55f; yr *= 0.55f;
            }

            float fl = filt[0][2].process (filt[0][1].process (filt[0][0].process (yl)));
            float fr = filt[1][2].process (filt[1][1].process (filt[1][0].process (yr)));
            if (mode == Diffusion)
                for (int k = 0; k < 3; ++k) { fl = ap[0][k].process (fl); fr = ap[1][k].process (fr); }
            if (sat > 0.001f)
            {
                fl = dsp::fastTanh (fl * drive) / drive;
                fr = dsp::fastTanh (fr * drive) / drive;
            }
            fbL = fl; fbR = fr;

            float wl, wr;
            if (pingpong)
            {
                const float mono = 0.5f * (inL[i] + inR[i]);
                wl = mono + fbR * feedback;
                wr = fbL * feedback;
            }
            else
            {
                wl = inL[i] + fbL * feedback;
                wr = inR[i] + fbR * feedback;
            }
            dl[0].push (dsp::clampf (wl, -4.f, 4.f));
            dl[1].push (dsp::clampf (wr, -4.f, 4.f));

            const float m = 0.5f * (fl + fr), s = 0.5f * (fl - fr) * width;
            outL[i] = m + s;
            outR[i] = m - s;
        }
    }

private:
    double fs = 48000.0;
    int mode = TapeEcho;
    float feedback = 0.35f, sat = 0.2f, modAmt = 0.2f, width = 0.7f, fbL = 0.f, fbR = 0.f;
    bool pingpong = false;
    dsp::DelayLine dl[2];
    dsp::AllpassDelay ap[2][3];
    dsp::Biquad filt[2][3];
    dsp::SmoothRandom wow, flutter;
    juce::SmoothedValue<float> timeL, timeR;
};

} // namespace tc
