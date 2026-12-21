// FDNReverb — 8-line feedback delay network with input diffusion, early reflections,
// per-line damping, modulated delays, shimmer (pitch-shifted feedback), freeze and infinite modes.
// Used by the master Reverb bus and by the TAPE CINEMA space (separate instances, separate roles).
#pragma once
#include "DspCore.h"

namespace tc::dsp
{

class FDNReverb
{
public:
    static constexpr int N = 8;

    struct Settings
    {
        float size = 1.f;          // 0.3 .. 2.5  (delay-length multiplier)
        float decaySec = 3.f;      // RT60 (mid band)
        float damping = 0.4f;      // 0..1  HF damping inside the loop
        float diffusion = 0.7f;    // 0..1  input allpass amount
        float density = 0.7f;      // 0..1  second diffusion stage + ER density
        float modDepth = 0.3f;     // 0..1
        float modRate = 0.4f;      // Hz
        float width = 1.f;         // 0..1.5
        float predelayMs = 20.f;
        float early = 0.3f;        // ER level
        float late = 1.f;          // tail level
        float inputLowpass = 20000.f;
        float lowCut = 60.f;
        float highCut = 18000.f;
        float shimmer = 0.f;       // 0..1 pitch-shifted energy fed back
        float shimmerSemis = 12.f;
        bool freeze = false;
        bool infinite = false;
    };

    void prepare (double sr)
    {
        fs = sr;
        const double scale = sr / 48000.0;
        for (int i = 0; i < N; ++i)
        {
            lines[i].prepare ((int) (kBaseMs[i] * 0.001 * 2.6 * sr) + (int) (64 * scale) + 16);
            damp[i].setCutoff (sr, 12000.0);
            lfo[i].prepare (sr, 1234u + (uint32_t) i * 7919u);
            lfo[i].setShape (LFO::Sine);
            lfo[i].setPhase ((double) i / N);
            curLen[i] = (float) (kBaseMs[i] * 0.001 * sr);
        }
        predelay[0].prepare ((int) (0.65 * sr));
        predelay[1].prepare ((int) (0.65 * sr));
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 4; ++k)
                diff[c][k].prepare ((int) (0.03 * sr));
        shifter.prepare (sr, 80.f);
        freezeRamp.prepare (sr, 0.05);
        freezeRamp.setImmediate (1.f);
        reset();
        setSettings (settings);
    }

    void reset()
    {
        for (int i = 0; i < N; ++i) { lines[i].reset(); damp[i].reset(); lfo[i].reset(); lfo[i].setPhase ((double) i / N); }
        for (auto& p : predelay) p.reset();
        for (auto& c : diff) for (auto& a : c) a.reset();
        for (auto& f : outFilt) for (auto& b : f) b.reset();
        inLp[0].reset(); inLp[1].reset();
        shifter.reset();
        shimmerState = 0.f;
    }

    void setSettings (const Settings& s)
    {
        settings = s;
        const float size = clampf (s.size, 0.3f, 2.5f);
        for (int i = 0; i < N; ++i)
        {
            targetLen[i] = (float) (kBaseMs[i] * 0.001 * size * fs);
            const double rt = s.infinite ? 600.0 : std::max (0.1, (double) s.decaySec);
            fbGain[i] = s.freeze ? 1.f : (float) std::pow (10.0, -3.0 * (targetLen[i] / fs) / rt);
            const double dampHz = s.freeze ? 20000.0 : 20000.0 * std::pow (0.04, (double) clampf (s.damping, 0.f, 1.f));
            damp[i].setCutoff (fs, dampHz);
            lfo[i].setRateHz (s.modRate * (0.75 + 0.07 * i));
        }
        const float g1 = 0.35f + 0.4f * clampf (s.diffusion, 0.f, 1.f);
        const float g2 = 0.25f + 0.45f * clampf (s.density, 0.f, 1.f);
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 4; ++k)
                diff[c][k].set ((float) (kDiffMs[c][k] * 0.001 * fs * (0.6 + 0.4 * size / 2.5)), k < 2 ? g1 : g2);

        inLp[0].setCutoff (fs, s.inputLowpass);
        inLp[1].setCutoff (fs, s.inputLowpass);
        for (int c = 0; c < 2; ++c)
        {
            outFilt[c][0].setCoefs (Biquad::HighPass, fs, s.lowCut, 0.707);
            outFilt[c][1].setCoefs (Biquad::LowPass, fs, s.highCut, 0.707);
        }
        predelaySamples = clampf (s.predelayMs, 0.f, 500.f) * 0.001f * (float) fs;
        erScale = size;
        shifter.setRatio (std::pow (2.f, s.shimmerSemis / 12.f));
        freezeRamp.setTarget (s.freeze ? 0.f : 1.f);
        modSamples = clampf (s.modDepth, 0.f, 1.f) * 10.f * (float) (fs / 48000.0) * (s.freeze ? 0.f : 1.f);
    }

    // Wet-only stereo output.
    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const float inNorm = 0.35f;
        const float shim = clampf (settings.shimmer, 0.f, 0.6f);
        const bool limitLoop = settings.infinite || shim > 0.f || settings.freeze;
        const float w = clampf (settings.width, 0.f, 1.5f);

        for (int s = 0; s < n; ++s)
        {
            const float inGate = freezeRamp.next();
            const float xl = inLp[0].process (inL[s]) * inGate;
            const float xr = inLp[1].process (inR[s]) * inGate;
            predelay[0].push (xl);
            predelay[1].push (xr);

            float pl = predelaySamples >= 1.f ? predelay[0].read (predelaySamples) : xl;
            float pr = predelaySamples >= 1.f ? predelay[1].read (predelaySamples) : xr;

            // Early reflections (tapped from the pre-delay line)
            float erL = 0.f, erR = 0.f;
            if (settings.early > 0.001f)
            {
                for (int k = 0; k < 6; ++k)
                {
                    erL += predelay[0].read (predelaySamples + (float) (kErMs[0][k] * 0.001 * fs) * erScale) * kErGain[k];
                    erR += predelay[1].read (predelaySamples + (float) (kErMs[1][k] * 0.001 * fs) * erScale) * kErGain[k];
                }
            }

            for (int k = 0; k < 4; ++k) { pl = diff[0][k].process (pl); pr = diff[1][k].process (pr); }

            float o[N];
            float sum = 0.f;
            for (int i = 0; i < N; ++i)
            {
                curLen[i] += (targetLen[i] - curLen[i]) * 0.0004f;
                const float mod = modSamples * lfo[i].next();
                o[i] = damp[i].process (lines[i].read (curLen[i] + mod));
                sum += o[i];
            }

            float shimIn = 0.f;
            if (shim > 0.f)
            {
                shimmerState = shifter.process (sum * (1.f / N));
                shimIn = shimmerState * shim;
            }

            const float hh = sum * (2.f / N);
            for (int i = 0; i < N; ++i)
            {
                float v = (o[i] - hh) * fbGain[i] * (1.f - 0.35f * shim)
                        + ((i & 1) ? pr : pl) * inNorm * kInSign[i]
                        + shimIn * kInSign[(i + 3) & 7];
                if (limitLoop)
                    v = 1.5f * fastTanh (v * (1.f / 1.5f));
                lines[i].push (v);
            }

            float lateL = 0.f, lateR = 0.f;
            for (int i = 0; i < N; ++i) { lateL += o[i] * kOutL[i]; lateR += o[i] * kOutR[i]; }
            lateL *= 0.5f; lateR *= 0.5f;

            const float mid = 0.5f * (lateL + lateR);
            const float side = 0.5f * (lateL - lateR) * w;
            float yl = (mid + side) * settings.late + erL * settings.early * 0.5f;
            float yr = (mid - side) * settings.late + erR * settings.early * 0.5f;

            yl = outFilt[0][1].process (outFilt[0][0].process (yl));
            yr = outFilt[1][1].process (outFilt[1][0].process (yr));
            outL[s] = sanitize (yl);
            outR[s] = sanitize (yr);
        }
    }

private:
    static constexpr double kBaseMs[N] = { 31.7, 37.9, 41.3, 47.9, 53.1, 61.3, 67.3, 73.7 };
    static constexpr double kDiffMs[2][4] = { { 4.77, 3.59, 12.73, 9.31 }, { 5.13, 3.91, 11.87, 8.97 } };
    static constexpr double kErMs[2][6] = { { 7.1, 11.3, 17.9, 23.3, 31.7, 41.9 }, { 8.3, 13.1, 19.7, 27.1, 35.3, 44.3 } };
    static constexpr float kErGain[6] = { 0.9f, 0.75f, 0.62f, 0.5f, 0.4f, 0.3f };
    static constexpr float kInSign[N] = { 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f, -1.f };
    static constexpr float kOutL[N]   = { 1.f, -1.f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f };
    static constexpr float kOutR[N]   = { 1.f, 1.f, -1.f, 1.f, 1.f, -1.f, -1.f, 1.f };

    double fs = 48000.0;
    Settings settings;
    DelayLine lines[N];
    OnePoleLP damp[N];
    LFO lfo[N];
    float curLen[N] {}, targetLen[N] {}, fbGain[N] {};
    DelayLine predelay[2];
    AllpassDelay diff[2][4];
    OnePoleLP inLp[2];
    Biquad outFilt[2][2];
    PitchShifter shifter;
    Ramp freezeRamp;
    float predelaySamples = 0.f, erScale = 1.f, modSamples = 0.f, shimmerState = 0.f;
};

} // namespace tc::dsp
