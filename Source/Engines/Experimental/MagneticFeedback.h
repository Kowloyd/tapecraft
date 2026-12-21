// MagneticFeedback — tape feedback loop with tone, band filter, saturation, modulation and diffusion.
// Safety: DC blocking, tanh saturation inside the loop, RMS loop-level governor and hard gain ceiling,
// so even feedback > 1 (Feedback mode) settles into bounded self-oscillation instead of running away.
#pragma once
#include "../../DSP/DspCore.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace tc::exp
{

struct FeedbackParams
{
    float amount = 0.3f, timeMs = 250.f, tone = 0.f, saturation = 0.3f, filterHz = 1200.f, modulation = 0.2f, diffusion = 0.3f;
    float maxGain = 0.9f;
};

class MagneticFeedback
{
public:
    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dl) d.prepare ((int) (2.2 * sr));
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) ap[c][k].prepare ((int) (0.03 * sr));
        for (auto& d : dc) d.prepare (sr);
        modR.prepare (sr, 909u); modR.setRate (0.8);
        timeSm.reset (sr, 0.25);
        amountSm.reset (sr, 0.05);
        loopEnv.setTimes (sr, 5.0, 300.0);
        reset();
    }
    void reset()
    {
        for (auto& d : dl) d.reset();
        for (auto& c : ap) for (auto& a : c) a.reset();
        for (auto& d : dc) d.reset();
        for (auto& f : hp) f.reset();
        for (auto& f : lp) f.reset();
        loopEnv.reset();
        timeSm.setCurrentAndTargetValue (prm.timeMs);
    }

    void setParams (const FeedbackParams& p) noexcept
    {
        prm = p;
        timeSm.setTargetValue (juce::jlimit (1.f, 2000.f, p.timeMs));
        amountSm.setTargetValue (juce::jlimit (0.f, 1.f, p.amount));
        // tone: -1 dark .. +1 bright; filter: band centre
        const double hpHz = std::max (20.0, p.filterHz * 0.25 * (p.tone > 0 ? 1.0 + 3.0 * p.tone : 1.0));
        const double lpHz = std::min (fs * 0.45, p.filterHz * 4.0 * (p.tone < 0 ? 1.0 + 0.9 * p.tone : 1.0 + p.tone));
        for (auto& f : hp) f.setCoefs (dsp::Biquad::HighPass, fs, hpHz, 0.6);
        for (auto& f : lp) f.setCoefs (dsp::Biquad::LowPass, fs, std::max (200.0, lpHz), 0.6);
        const float g = 0.7f * p.diffusion;
        const double apMs[2][2] = { { 7.3, 11.9 }, { 8.1, 13.3 } };
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) ap[c][k].set ((float) (apMs[c][k] * 0.001 * fs), g);
    }


    // Adds the feedback echo stream to the signal (in-place).
    void process (float* L, float* R, int n) noexcept
    {
        const float drive = 1.f + prm.saturation * 4.f;
        for (int i = 0; i < n; ++i)
        {
            const float amt = amountSm.getNextValue();
            const float fb = amt * prm.maxGain;               // loop gain
            const float echo = std::min (1.f, amt * 2.5f);     // audible echo level
            const float t = timeSm.getNextValue() * 0.001f * (float) fs;
            const float mod = prm.modulation * modR.next() * 0.003f * (float) fs;
            float sl = dl[0].read (std::max (2.f, t + mod));
            float sr = dl[1].read (std::max (2.f, t - mod * 0.7f));

            sl = lp[0].process (hp[0].process (sl));
            sr = lp[1].process (hp[1].process (sr));
            if (prm.diffusion > 0.001f)
            {
                sl = ap[0][1].process (ap[0][0].process (sl));
                sr = ap[1][1].process (ap[1][0].process (sr));
            }
            sl = dc[0].process (dsp::fastTanh (sl * drive) / drive * (1.f + 0.3f * prm.saturation));
            sr = dc[1].process (dsp::fastTanh (sr * drive) / drive * (1.f + 0.3f * prm.saturation));

            // loop-level governor
            const float e = loopEnv.process (std::max (std::abs (sl), std::abs (sr)));
            const float gov = e > 0.8f ? 0.8f / e : 1.f;

            dl[0].push (dsp::clampf (L[i] + sl * fb * gov, -4.f, 4.f));
            dl[1].push (dsp::clampf (R[i] + sr * fb * gov, -4.f, 4.f));
            L[i] += sl * gov * echo;
            R[i] += sr * gov * echo;
        }
    }

private:
    double fs = 48000.0;
    FeedbackParams prm;
    dsp::DelayLine dl[2];
    dsp::AllpassDelay ap[2][2];
    dsp::Biquad hp[2], lp[2];
    dsp::DCBlocker dc[2];
    dsp::SmoothRandom modR;
    dsp::EnvelopeFollower loopEnv;
    juce::SmoothedValue<float> timeSm, amountSm;
};

} // namespace tc::exp
