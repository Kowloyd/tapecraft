// DspCore.h — reusable real-time-safe DSP building blocks (header-only).
// All memory is allocated in prepare(); process functions never allocate.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <array>

namespace tc::dsp
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float dbToGain (float db) noexcept   { return db <= -100.f ? 0.f : std::pow (10.f, db * 0.05f); }
inline float gainToDb (float g) noexcept    { return g > 1.0e-6f ? 20.f * std::log10 (g) : -120.f; }
inline float clampf (float x, float lo, float hi) noexcept { return x < lo ? lo : (x > hi ? hi : x); }
inline float lerpf (float a, float b, float t) noexcept { return a + (b - a) * t; }

// Pade-style tanh approximation, accurate to ~1e-3 in [-3,3], exactly saturating beyond.
inline float fastTanh (float x) noexcept
{
    x = clampf (x, -3.f, 3.f);
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}

inline float sanitize (float x) noexcept { return std::isfinite (x) ? x : 0.f; }

inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
{
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

// ------------------------------------------------------------------------------------------
class Rng
{
public:
    explicit Rng (uint32_t seed = 0x9E3779B9u) : s (seed ? seed : 1u) {}
    void seed (uint32_t v) noexcept { s = v ? v : 1u; }
    uint32_t nextU() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() noexcept { return (float) (nextU() >> 8) * (1.0f / 16777216.0f); }
    float bip() noexcept { return uni() * 2.f - 1.f; }
private:
    uint32_t s;
};

// Smoothly interpolated (raised-cosine) bipolar random signal.
class SmoothRandom
{
public:
    void prepare (double sr, uint32_t seedValue) { fs = sr; rng.seed (seedValue); a = rng.bip(); b = rng.bip(); phase = 0.0; }
    void setRate (double hz) noexcept { inc = hz / fs; }
    float next() noexcept
    {
        phase += inc;
        while (phase >= 1.0) { phase -= 1.0; a = b; b = rng.bip(); }
        const float t = 0.5f - 0.5f * (float) std::cos (kPi * phase);
        return a + (b - a) * t;
    }
    float advance (int n) noexcept
    {
        phase += inc * n;
        while (phase >= 1.0) { phase -= 1.0; a = b; b = rng.bip(); }
        const float t = 0.5f - 0.5f * (float) std::cos (kPi * phase);
        return a + (b - a) * t;
    }
private:
    double fs = 44100.0, phase = 0.0, inc = 0.0;
    float a = 0.f, b = 0.f;
    Rng rng;
};

// ------------------------------------------------------------------------------------------
// Multi-shape LFO. Output bipolar -1..1.
class LFO
{
public:
    enum Shape { Sine = 0, Triangle, Saw, Square, Random, SampleHold, Chaos };

    void prepare (double sr, uint32_t seed) { fs = sr; rng.seed (seed); reset(); }
    void reset() noexcept { phase = 0.0; prevVal = 0.f; targetVal = rng.bip(); chaosX = 0.37f; holdVal = 0.f; }
    void setShape (int s) noexcept { shape = s; }
    void setRateHz (double hz) noexcept { inc = std::max (0.0, hz) / fs; }
    void setPhase (double p) noexcept
    {
        const double np = p - std::floor (p);
        if (np < phase) onWrap();
        phase = np;
    }
    double getPhase() const noexcept { return phase; }

    float next() noexcept { return advance (1); }

    float advance (int n) noexcept
    {
        phase += inc * n;
        while (phase >= 1.0) { phase -= 1.0; onWrap(); }
        return value();
    }

    float value() const noexcept
    {
        const float p = (float) phase;
        switch (shape)
        {
            case Sine:       return (float) std::sin (kTwoPi * phase);
            case Triangle:   return p < 0.5f ? (4.f * p - 1.f) : (3.f - 4.f * p);
            case Saw:        return 2.f * p - 1.f;
            case Square:     return p < 0.5f ? 1.f : -1.f;
            case Random:
            case Chaos:
            {
                const float t = 0.5f - 0.5f * (float) std::cos (kPi * phase);
                return prevVal + (targetVal - prevVal) * t;
            }
            case SampleHold: return holdVal;
            default:         return 0.f;
        }
    }

private:
    void onWrap() noexcept
    {
        prevVal = targetVal;
        if (shape == Chaos)
        {
            chaosX = 3.99f * chaosX * (1.f - chaosX);          // logistic map, chaotic regime
            if (chaosX <= 0.0001f || chaosX >= 0.9999f) chaosX = 0.37f;
            targetVal = chaosX * 2.f - 1.f;
        }
        else
        {
            targetVal = rng.bip();
        }
        holdVal = rng.bip();
    }

    double fs = 44100.0, phase = 0.0, inc = 0.0;
    int shape = Sine;
    float prevVal = 0.f, targetVal = 0.f, holdVal = 0.f, chaosX = 0.37f;
    Rng rng;
};

// ------------------------------------------------------------------------------------------
class OnePoleLP
{
public:
    void setCutoff (double fs, double hz) noexcept { a = (float) (1.0 - std::exp (-kTwoPi * std::min (hz, fs * 0.49) / fs)); }
    float process (float x) noexcept { z += a * (x - z); return z; }
    void reset (float v = 0.f) noexcept { z = v; }
    float state() const noexcept { return z; }
private:
    float a = 1.f, z = 0.f;
};

class OnePoleHP
{
public:
    void setCutoff (double fs, double hz) noexcept { lp.setCutoff (fs, hz); }
    float process (float x) noexcept { return x - lp.process (x); }
    void reset() noexcept { lp.reset(); }
private:
    OnePoleLP lp;
};

class DCBlocker
{
public:
    void prepare (double fs) noexcept { R = (float) (1.0 - kTwoPi * 8.0 / fs); reset(); }
    float process (float x) noexcept { const float y = x - xp + R * yp; xp = x; yp = y; return y; }
    void reset() noexcept { xp = yp = 0.f; }
private:
    float R = 0.999f, xp = 0.f, yp = 0.f;
};

// RBJ biquad, transposed direct form II with double-precision state.
class Biquad
{
public:
    enum Type { LowPass, HighPass, BandPass, Peak, LowShelf, HighShelf, AllPass, Notch };

    void setCoefs (Type t, double fs, double f, double q, double gainDb = 0.0) noexcept
    {
        f = std::clamp (f, 5.0, fs * 0.49);
        q = std::max (q, 0.05);
        const double w0 = kTwoPi * f / fs;
        const double c = std::cos (w0), s = std::sin (w0);
        const double alpha = s / (2.0 * q);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double sa = 2.0 * std::sqrt (A) * alpha;
        double b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;

        switch (t)
        {
            case LowPass:  b0 = (1 - c) * 0.5; b1 = 1 - c; b2 = b0; a0 = 1 + alpha; a1 = -2 * c; a2 = 1 - alpha; break;
            case HighPass: b0 = (1 + c) * 0.5; b1 = -(1 + c); b2 = b0; a0 = 1 + alpha; a1 = -2 * c; a2 = 1 - alpha; break;
            case BandPass: b0 = alpha; b1 = 0; b2 = -alpha; a0 = 1 + alpha; a1 = -2 * c; a2 = 1 - alpha; break;
            case Peak:     b0 = 1 + alpha * A; b1 = -2 * c; b2 = 1 - alpha * A; a0 = 1 + alpha / A; a1 = -2 * c; a2 = 1 - alpha / A; break;
            case LowShelf:
                b0 = A * ((A + 1) - (A - 1) * c + sa); b1 = 2 * A * ((A - 1) - (A + 1) * c); b2 = A * ((A + 1) - (A - 1) * c - sa);
                a0 = (A + 1) + (A - 1) * c + sa;      a1 = -2 * ((A - 1) + (A + 1) * c);    a2 = (A + 1) + (A - 1) * c - sa;
                break;
            case HighShelf:
                b0 = A * ((A + 1) + (A - 1) * c + sa); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - sa);
                a0 = (A + 1) - (A - 1) * c + sa;      a1 = 2 * ((A - 1) - (A + 1) * c);      a2 = (A + 1) - (A - 1) * c - sa;
                break;
            case AllPass:  b0 = 1 - alpha; b1 = -2 * c; b2 = 1 + alpha; a0 = 1 + alpha; a1 = -2 * c; a2 = 1 - alpha; break;
            case Notch:    b0 = 1; b1 = -2 * c; b2 = 1; a0 = 1 + alpha; a1 = -2 * c; a2 = 1 - alpha; break;
        }
        const double inv = 1.0 / a0;
        cb0 = b0 * inv; cb1 = b1 * inv; cb2 = b2 * inv; ca1 = a1 * inv; ca2 = a2 * inv;
    }

    void setIdentity() noexcept { cb0 = 1; cb1 = cb2 = ca1 = ca2 = 0; }

    float process (float xin) noexcept
    {
        const double x = xin;
        const double y = cb0 * x + z1;
        z1 = cb1 * x - ca1 * y + z2;
        z2 = cb2 * x - ca2 * y;
        return (float) y;
    }
    void reset() noexcept { z1 = z2 = 0.0; }

private:
    double cb0 = 1, cb1 = 0, cb2 = 0, ca1 = 0, ca2 = 0, z1 = 0, z2 = 0;
};

// Topology-preserving-transform state variable filter (stable under fast modulation).
class SVF
{
public:
    struct Out { float lp, bp, hp; };
    void setParams (double fs, double f, double q) noexcept
    {
        f = std::clamp (f, 5.0, fs * 0.49);
        g = std::tan (kPi * f / fs);
        k = 1.0 / std::max (q, 0.05);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    Out process (float x) noexcept
    {
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        return { (float) v2, (float) v1, (float) (x - k * v1 - v2) };
    }
    void reset() noexcept { ic1 = ic2 = 0.0; }
private:
    double g = 0.1, k = 1.4, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
};

// ------------------------------------------------------------------------------------------
// Power-of-two circular delay line with Hermite interpolation.
class DelayLine
{
public:
    void prepare (int maxDelaySamples)
    {
        int sz = 16;
        while (sz < maxDelaySamples + 8) sz <<= 1;
        buf.assign ((size_t) sz, 0.f);
        mask = sz - 1;
        w = 0;
    }
    void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.f); w = 0; }
    void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }

    // d = 0 returns the sample most recently pushed.
    float readInt (int d) const noexcept { return buf[(size_t) ((w - 1 - d) & mask)]; }

    // Fractional read, d >= 1 recommended.
    float read (float d) const noexcept
    {
        d = clampf (d, 1.f, (float) (mask - 4));
        const int i = (int) d;
        const float t = d - (float) i;
        const float xm1 = buf[(size_t) ((w - i) & mask)];
        const float x0  = buf[(size_t) ((w - 1 - i) & mask)];
        const float x1  = buf[(size_t) ((w - 2 - i) & mask)];
        const float x2  = buf[(size_t) ((w - 3 - i) & mask)];
        return hermite (xm1, x0, x1, x2, t);
    }
    int maxDelay() const noexcept { return mask - 4; }
    int writeIndex() const noexcept { return w; }
    int sizeMask() const noexcept { return mask; }
    float* data() noexcept { return buf.data(); }
    const float* data() const noexcept { return buf.data(); }

private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

// Schroeder allpass built on a modulatable delay line.
class AllpassDelay
{
public:
    void prepare (int maxSamples) { dl.prepare (maxSamples + 4); }
    void reset() noexcept { dl.reset(); }
    void set (float delaySamples, float gain) noexcept { d = std::max (1.f, delaySamples); g = gain; }
    float process (float x, float mod = 0.f) noexcept
    {
        const float delayed = dl.read (d + mod);
        const float v = x + g * delayed;
        dl.push (v);
        return delayed - g * v;
    }
private:
    DelayLine dl;
    float d = 1.f, g = 0.5f;
};

// ------------------------------------------------------------------------------------------
class EnvelopeFollower
{
public:
    void setTimes (double fs, double attackMs, double releaseMs) noexcept
    {
        att = (float) (1.0 - std::exp (-1.0 / (std::max (0.01, attackMs) * 0.001 * fs)));
        rel = (float) (1.0 - std::exp (-1.0 / (std::max (0.01, releaseMs) * 0.001 * fs)));
    }
    float process (float x) noexcept
    {
        const float a = std::abs (x);
        env += (a > env ? att : rel) * (a - env);
        return env;
    }
    float value() const noexcept { return env; }
    void reset() noexcept { env = 0.f; }
private:
    float att = 0.1f, rel = 0.01f, env = 0.f;
};

// Linear ramp smoother with an exact sample count (click-free gain/mix transitions).
class Ramp
{
public:
    void prepare (double fs, double seconds) noexcept { len = std::max (1, (int) (fs * seconds)); }
    void setTarget (float t) noexcept
    {
        if (t == target) return;
        target = t;
        steps = len;
        step = (target - cur) / (float) steps;
    }
    void setImmediate (float v) noexcept { cur = target = v; steps = 0; step = 0.f; }
    float next() noexcept
    {
        if (steps > 0) { cur += step; if (--steps == 0) cur = target; }
        return cur;
    }
    float current() const noexcept { return cur; }
    float getTarget() const noexcept { return target; }
    bool isRamping() const noexcept { return steps > 0; }
private:
    float cur = 0.f, target = 0.f, step = 0.f;
    int steps = 0, len = 1000;
};

// Delay-based pitch shifter (two crossfaded taps, constant-power-sum Hann windows).
class PitchShifter
{
public:
    void prepare (double sr, float windowMs = 60.f)
    {
        fs = sr;
        win = std::max (64.f, windowMs * 0.001f * (float) sr);
        dl.prepare ((int) (win * 2.f) + 16);
        reset();
    }
    void reset() noexcept { dl.reset(); phase = 0.0; }
    void setRatio (float r) noexcept { ratio = clampf (r, 0.25f, 4.f); }
    float process (float x) noexcept
    {
        dl.push (x);
        phase += (1.0 - (double) ratio) / (double) win;
        phase -= std::floor (phase);
        double p2 = phase + 0.5; p2 -= std::floor (p2);
        const float s1 = (float) std::sin (kPi * phase);
        const float s2 = (float) std::sin (kPi * p2);
        return dl.read ((float) phase * win + 2.f) * s1 * s1 + dl.read ((float) p2 * win + 2.f) * s2 * s2;
    }
private:
    DelayLine dl;
    double fs = 44100.0, phase = 0.0;
    float win = 2048.f, ratio = 1.f;
};

// Equal-power pan gains for -1..1
inline void panGains (float pan, float& gl, float& gr) noexcept
{
    const float a = (clampf (pan, -1.f, 1.f) + 1.f) * 0.25f * (float) kPi;
    gl = std::cos (a) * 1.41421356f;
    gr = std::sin (a) * 1.41421356f;
    gl = std::min (gl, 1.f);
    gr = std::min (gr, 1.f);
}

} // namespace tc::dsp
