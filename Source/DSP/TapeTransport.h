// TapeTransport — varispeed tape path: fixed base delay + transport modulation (wow/flutter),
// plus physically-behaved Tape Stop / Tape Start (pitch and brightness follow tape speed).
//
// Delay model: the read head lags the write head by (base + lag + mod). While the tape speed s < 1,
// lag grows by (1 - s) per sample, which produces the falling pitch of a stopping reel.
// After a restart the accumulated lag is removed with a short crossfade (CatchUp state).
#pragma once
#include "DspCore.h"

namespace tc::dsp
{

class TapeTransport
{
public:
    enum State { Running, Stopping, Stopped, Starting, CatchUp };

    void prepare (double sr, float baseDelayMs, float maxLagSeconds)
    {
        fs = sr;
        base = std::max (2.f, baseDelayMs * 0.001f * (float) sr);
        maxLag = maxLagSeconds * (float) sr;
        for (auto& d : dl) d.prepare ((int) (base + maxLag) + 64);
        for (auto& f : lp) f.setCutoff (sr, 20000.0);
        catchLen = (int) (0.06 * sr);
        reset();
    }

    void reset() noexcept
    {
        for (auto& d : dl) d.reset();
        for (auto& f : lp) f.reset();
        state = running ? Running : Stopped;
        speed = running ? 1.0 : 0.0;
        lag = 0.0;
        catchPos = 0;
    }

    void setRunning (bool run, float rampSeconds) noexcept
    {
        rampInc = 1.0 / std::max (1.0, (double) rampSeconds * fs);
        if (run == running) return;
        running = run;
        if (run)
        {
            if (state == Stopped) { lag = 0.0; speed = 0.0; }
            state = Starting;
        }
        else
        {
            if (state == CatchUp) { lag = 0.0; }
            state = Stopping;
        }
    }

    int baseDelaySamples() const noexcept { return (int) std::lround (base); }
    float currentSpeed() const noexcept { return (float) speed; }
    State getState() const noexcept { return state; }
    bool isTransparent() const noexcept { return state == Running; }

    // modDelta: per-sample extra delay (samples), may be nullptr; clamped to +-(base - 2).
    void process (float* L, float* R, int n, const float* modDelta) noexcept
    {
        const float modLimit = base - 2.f;
        for (int i = 0; i < n; ++i)
        {
            dl[0].push (L[i]);
            dl[1].push (R[i]);
            const float mod = modDelta != nullptr ? clampf (modDelta[i], -modLimit, modLimit) : 0.f;

            switch (state)
            {
                case Running: break;
                case Stopping:
                    speed -= rampInc;
                    if (speed <= 0.0) { speed = 0.0; state = Stopped; }
                    lag += 1.0 - speed;
                    break;
                case Stopped: break;
                case Starting:
                    speed += rampInc;
                    lag += 1.0 - std::min (1.0, speed);
                    if (speed >= 1.0) { speed = 1.0; state = CatchUp; catchPos = 0; }
                    break;
                case CatchUp:
                    if (++catchPos >= catchLen) { state = Running; lag = 0.0; }
                    break;
            }

            if (lag > maxLag) { lag = maxLag; speed = 0.0; if (state == Stopping) state = Stopped; }

            float yl, yr;
            if (state == Stopped)
            {
                yl = yr = 0.f;
            }
            else if (state == CatchUp)
            {
                const float t = (float) catchPos / (float) catchLen;
                const float g1 = std::cos (t * 0.5f * (float) kPi), g2 = std::sin (t * 0.5f * (float) kPi);
                const float dLag = base + (float) lag + mod, dNom = base + mod;
                yl = dl[0].read (dLag) * g1 + dl[0].read (dNom) * g2;
                yr = dl[1].read (dLag) * g1 + dl[1].read (dNom) * g2;
            }
            else
            {
                const float d = base + (float) lag + mod;
                yl = dl[0].read (d);
                yr = dl[1].read (d);
            }

            if (state != Running && state != CatchUp)
            {
                // tape slowing: brightness and level follow the speed
                const double hz = 150.0 + 19850.0 * speed * speed;
                lp[0].setCutoff (fs, hz);
                lp[1].setCutoff (fs, hz);
                const float g = clampf ((float) speed * 6.f, 0.f, 1.f);
                yl = lp[0].process (yl) * g;
                yr = lp[1].process (yr) * g;
            }
            else
            {
                lp[0].reset (yl);
                lp[1].reset (yr);
            }
            L[i] = yl;
            R[i] = yr;
        }
    }

private:
    double fs = 48000.0, speed = 1.0, lag = 0.0, rampInc = 1e-4;
    float base = 144.f, maxLag = 96000.f;
    int catchLen = 2880, catchPos = 0;
    bool running = true;
    State state = Running;
    DelayLine dl[2];
    OnePoleLP lp[2];
};

} // namespace tc::dsp
