// Look-ahead stereo-linked peak limiter (sample-peak).
// gain target = min(1, ceiling/|x|) -> sliding minimum over the look-ahead window -> release
// smoothing -> moving-average over the window. The averaged gain is guaranteed to be <= the
// required gain when the peak reaches the output, so no clipping and no instantaneous gain steps
// (no added distortion). Latency = look-ahead - 1 sample (~1.5 ms), constant whether enabled or not.
#pragma once
#include "../DSP/DspCore.h"

namespace tc
{

class Limiter
{
public:
    void prepare (double sr)
    {
        fs = sr;
        la = std::max (8, (int) std::lround (0.0015 * sr));
        audio[0].prepare (la + 8);
        audio[1].prepare (la + 8);
        dequeVal.assign ((size_t) (la + 2), 1.f);
        dequeIdx.assign ((size_t) (la + 2), 0);
        avgRing.assign ((size_t) la, 1.f);
        reset();
    }
    void reset()
    {
        audio[0].reset(); audio[1].reset();
        std::fill (avgRing.begin(), avgRing.end(), 1.f);
        avgSum = (double) la;
        avgPos = 0; head = tail = 0; counter = 0; relState = 1.f; grDb = 0.f;
    }
    int getLatencySamples() const noexcept { return la - 1; }
    float getGainReductionDb() const noexcept { return grDb; }

    void setParams (bool enabled, float ceilingDb, float releaseMs) noexcept
    {
        on = enabled;
        ceiling = dsp::dbToGain (ceilingDb);
        relCoef = (float) (1.0 - std::exp (-1.0 / (std::max (1.0f, releaseMs) * 0.001 * fs)));
    }

    void process (float* L, float* R, int n) noexcept
    {
        float minGain = 1.f;
        for (int i = 0; i < n; ++i)
        {
            const float pk = std::max (std::abs (L[i]), std::abs (R[i]));
            const float target = (on && pk > ceiling) ? ceiling / pk : 1.f;

            // sliding window minimum (monotonic deque, capacity la+2)
            const int cap = la + 2;
            while (head != tail && dequeVal[(size_t) ((tail - 1 + cap) % cap)] >= target) tail = (tail - 1 + cap) % cap;
            dequeVal[(size_t) tail] = target; dequeIdx[(size_t) tail] = counter; tail = (tail + 1) % cap;
            while (dequeIdx[(size_t) head] <= counter - la) head = (head + 1) % cap;
            const float wmin = dequeVal[(size_t) head];
            ++counter;

            // release (attack is instantaneous here; smoothness comes from the averaging below)
            relState = wmin < relState ? wmin : relState + (wmin - relState) * relCoef;

            // moving average over the look-ahead window
            avgSum += (double) relState - avgRing[(size_t) avgPos];
            avgRing[(size_t) avgPos] = relState;
            avgPos = (avgPos + 1) % la;
            float g = (float) (avgSum / la);
            g = std::min (g, 1.f);

            audio[0].push (L[i]);
            audio[1].push (R[i]);
            float yl = audio[0].readInt (la - 1) * g;
            float yr = audio[1].readInt (la - 1) * g;
            if (on)
            {
                yl = dsp::clampf (yl, -ceiling, ceiling);   // safety net (should never engage)
                yr = dsp::clampf (yr, -ceiling, ceiling);
            }
            L[i] = yl; R[i] = yr;
            minGain = std::min (minGain, g);
        }
        grDb = -dsp::gainToDb (minGain);
    }

private:
    double fs = 48000.0;
    int la = 72;
    bool on = true;
    float ceiling = 0.966f, relCoef = 0.001f, relState = 1.f, grDb = 0.f;
    dsp::DelayLine audio[2];
    std::vector<float> dequeVal, avgRing;
    std::vector<long long> dequeIdx;
    long long counter = 0;
    int head = 0, tail = 0, avgPos = 0;
    double avgSum = 72.0;
};

} // namespace tc
