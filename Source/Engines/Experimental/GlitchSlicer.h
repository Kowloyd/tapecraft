// GlitchSlicer — tempo-synchronised stutter/repeat processor (Experimental "Glitch" mode).
// On every grid step a stutter is triggered with probability = Random; the most recent slice is
// repeated N times, optionally reversed and pitched, with click-free edge fades (Texture = hardness).
#pragma once
#include "../../DSP/DspCore.h"
#include "../../Core/ProcessContext.h"

namespace tc::exp
{

class GlitchSlicer
{
public:
    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dl) d.prepare ((int) (4.5 * sr));
        mixRamp.prepare (sr, 0.004);
        reset();
    }
    void reset()
    {
        for (auto& d : dl) d.reset();
        active = false; lastStep = -1; fresh = 0; freeCounter = 0.0;
        mixRamp.setImmediate (0.f);
    }

    void setParams (int division, int repeats, float probability, float pitchSemis, bool reverse, float texture) noexcept
    {
        div = division; reps = std::max (1, repeats); prob = probability;
        ratio = std::pow (2.f, pitchSemis / 12.f); rev = reverse; tex = texture;
    }

    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
    {
        const double stepLen = std::min (ctx.divisionSamples (div), 4.0 * fs);
        for (int i = 0; i < n; ++i)
        {
            // while a stutter plays, recording pauses so the captured slice stays intact
            if (! active)
            {
                dl[0].push (L[i]);
                dl[1].push (R[i]);
                ++fresh;
            }

            long step;
            if (ctx.isPlaying && ctx.ppqValid)
                step = (long) std::floor ((ctx.ppq * ctx.samplesPerBeat() + i) / stepLen);
            else
            {
                freeCounter += 1.0;
                step = (long) std::floor (freeCounter / stepLen);
            }

            if (step != lastStep)
            {
                lastStep = step;
                if (! active && fresh >= (long) stepLen && rng.uni() < prob)
                {
                    active = true;
                    sliceLen = std::max (32, (int) stepLen);
                    playPos = 0.0;
                    totalLeft = sliceLen * reps;
                    fresh = 0;
                    mixRamp.setTarget (1.f);
                }
            }

            float wl = 0.f, wr = 0.f;
            if (active)
            {
                // read inside the captured slice (recording is paused, so delay = sliceLen - index)
                const double slicePos = std::fmod (playPos, (double) sliceLen);
                const double readIdx = rev ? (double) sliceLen - slicePos : slicePos;
                const float d = (float) std::max (1.0, (double) sliceLen - readIdx);
                const float fadeLen = std::max (16.f, (1.f - tex) * 0.004f * (float) fs + 16.f);
                const float edge = (float) std::min (slicePos, (double) sliceLen - slicePos);
                const float g = dsp::clampf (edge / fadeLen, 0.f, 1.f);
                wl = dl[0].read (d) * g;
                wr = dl[1].read (d) * g;
                playPos += ratio;
                if (--totalLeft <= 0) { active = false; mixRamp.setTarget (0.f); }
            }

            const float m = mixRamp.next();
            L[i] = L[i] * (1.f - m) + wl * m;
            R[i] = R[i] * (1.f - m) + wr * m;
        }
    }

private:
    double fs = 48000.0, playPos = 0.0, freeCounter = 0.0;
    dsp::DelayLine dl[2];
    dsp::Ramp mixRamp;
    dsp::Rng rng { 0x611Cu };
    int div = 10, reps = 4, sliceLen = 4800, totalLeft = 0;
    long lastStep = -1, fresh = 0;
    float prob = 0.3f, ratio = 1.f, tex = 0.5f;
    bool rev = false, active = false;
};

} // namespace tc::exp
