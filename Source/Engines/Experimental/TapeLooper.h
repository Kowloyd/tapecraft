// TapeLooper — Freeze / Reverse / Half & Double speed / Reverse loop / Loop length & position /
// Crossfade / Infinite Tape.
//   Infinite OFF: the loop re-anchors to the most recent audio at every loop cycle (rolling tape loop).
//   Infinite ON : recording into the loop buffer stops; the captured loop repeats indefinitely.
#pragma once
#include "../../DSP/DspCore.h"
#include <juce_core/juce_core.h>

namespace tc::exp
{

class TapeLooper
{
public:
    static constexpr float kSeconds = 8.f;

    void prepare (double sr)
    {
        fs = sr;
        size = 1; while (size < (int) (kSeconds * sr)) size <<= 1;
        mask = size - 1;
        bufL.assign ((size_t) size, 0.f); bufR.assign ((size_t) size, 0.f);
        mixRamp.prepare (sr, 0.02);
        reset();
    }
    void reset()
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        w = 0; looping = false; mixRamp.setImmediate (0.f); phase = 0.0;
    }

    void setParams (bool on, float lengthSamples, float position, int speedIdx, bool reverse, float xfadeMs, bool infinite) noexcept
    {
        len = juce::jlimit (64.f, (float) size * 0.45f, lengthSamples);
        pos = position;
        spd = speedIdx == 0 ? 0.5 : (speedIdx == 2 ? 2.0 : 1.0);
        rev = reverse;
        xf = std::max (8.f, xfadeMs * 0.001f * (float) fs);
        xf = std::min (xf, len * 0.45f);
        inf = infinite;
        if (on && ! looping) { looping = true; capture(); mixRamp.setTarget (1.f); }
        if (! on && looping) { looping = false; mixRamp.setTarget (0.f); }
    }

    bool isAudible() const noexcept { return looping || mixRamp.isRamping() || mixRamp.current() > 0.f; }

    void process (float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            if (! (inf && looping))
            {
                bufL[(size_t) w] = L[i];
                bufR[(size_t) w] = R[i];
                w = (w + 1) & mask;
            }

            float yl = 0.f, yr = 0.f;
            if (looping || mixRamp.current() > 0.f)
            {
                phase += spd;
                if (phase >= len)
                {
                    phase -= len;
                    if (! inf) capture();
                }
                const double p = rev ? (double) len - phase : phase;
                yl = readLoop (bufL, p);
                yr = readLoop (bufR, p);
                // boundary crossfade: blend with the material just past the loop end
                const double distEnd = (double) len - phase;
                if (distEnd < xf)
                {
                    const float t = (float) (distEnd / xf);
                    const double p2 = rev ? (double) len - (phase - len) : phase - (double) len;
                    yl = yl * t + readLoop (bufL, p2) * (1.f - t);
                    yr = yr * t + readLoop (bufR, p2) * (1.f - t);
                }
            }
            const float m = mixRamp.next();
            L[i] = L[i] * (1.f - m) + yl * m;
            R[i] = R[i] * (1.f - m) + yr * m;
        }
    }

private:
    void capture() noexcept
    {
        const double back = (double) len + pos * ((double) size * 0.5 - len) + 8.0;
        start = (double) w - back;
    }
    float readLoop (const std::vector<float>& b, double p) const noexcept
    {
        const double x = start + p;
        const double fl = std::floor (x);
        const int i = (int) fl;
        const float t = (float) (x - fl);
        return dsp::hermite (b[(size_t) ((i - 1) & mask)], b[(size_t) (i & mask)], b[(size_t) ((i + 1) & mask)], b[(size_t) ((i + 2) & mask)], t);
    }

    double fs = 48000.0, phase = 0.0, start = 0.0, spd = 1.0;
    std::vector<float> bufL, bufR;
    int size = 0, mask = 0, w = 0;
    float len = 24000.f, pos = 0.f, xf = 480.f;
    bool rev = false, inf = false, looping = false;
    dsp::Ramp mixRamp;
};

} // namespace tc::exp
