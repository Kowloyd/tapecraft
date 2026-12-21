// TapeDegradation — creative tape wear: age, oxidation, dropouts (random / tempo-synced),
// damage (bit & sample-rate erosion), program-dependent frequency decay, dynamic instability,
// crackle and hiss artifacts.
#pragma once
#include "../../DSP/DspCore.h"
#include "../../Core/ProcessContext.h"

namespace tc::exp
{

struct DegradationParams
{
    float age = 0, oxidation = 0, dropouts = 0, damage = 0, freqDecay = 0, dynInstability = 0, noise = 0, texture = 0.4f;
    bool dropoutSync = false;
    bool crusherFull = false;      // Degrade mode: crusher at full intensity
};

class TapeDegradation
{
public:
    void prepare (double sr)
    {
        fs = sr;
        oxRand.prepare (sr, 101u); oxRand.setRate (28.0);
        dynRand.prepare (sr, 202u); dynRand.setRate (4.0);
        for (auto& e : env) e.setTimes (sr, 1.0, 400.0);
        crackleLp.setCutoff (sr, 3500.0);
        reset();
    }
    void reset()
    {
        for (auto& f : ageLp) f.reset();
        for (auto& f : decayLp) f.reset();
        for (auto& e : env) e.reset();
        dropLen = 0; holdPhase = 0.f; holdL = holdR = 0.f; lastStep = -1;
    }

    void setParams (const DegradationParams& p) noexcept
    {
        prm = p;
        for (auto& f : ageLp) f.setParams (fs, 20000.0 * std::pow (0.15, (double) p.age), 0.65);
        for (auto& e : env) e.setTimes (fs, 1.0, 60.0 + 2000.0 * p.freqDecay);
    }

    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
    {
        const float crush = prm.damage * (prm.crusherFull ? 1.f : 0.3f);
        const float bits = 16.f - 12.f * crush;
        const float levels = std::pow (2.f, bits - 1.f);
        const float holdInc = 1.f / (1.f + crush * crush * 31.f);
        const float dither = (1.f - prm.texture) / levels;

        // tempo-synced dropout grid (1/16 notes)
        const double spStep = ctx.samplesPerBeat() * 0.25;

        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];

            // age: HF loss + slight level loss
            if (prm.age > 0.001f)
            {
                l = ageLp[0].process (l).lp * (1.f - 0.15f * prm.age);
                r = ageLp[1].process (r).lp * (1.f - 0.15f * prm.age);
            }

            // frequency decay: transients bright, tails dark (cutoff follows the envelope)
            if (prm.freqDecay > 0.001f)
            {
                const float e = std::max (env[0].process (l), env[1].process (r));
                const float bright = dsp::clampf (e * 6.f, 0.f, 1.f);
                const double hz = 400.0 + 18000.0 * std::pow ((double) bright, 0.7) * (1.0 - 0.8 * prm.freqDecay) + 18000.0 * (1.0 - prm.freqDecay) * 0.2;
                decayLp[0].setParams (fs, hz, 0.7);
                decayLp[1].setParams (fs, hz, 0.7);
                l = decayLp[0].process (l).lp;
                r = decayLp[1].process (r).lp;
            }

            // oxidation: grainy amplitude modulation
            if (prm.oxidation > 0.001f)
            {
                const float g = 1.f - prm.oxidation * 0.55f * std::abs (oxRand.next());
                l *= g; r *= g;
            }

            // dynamic instability: slow level wobble (up to ~6 dB)
            if (prm.dynInstability > 0.001f)
            {
                const float g = dsp::dbToGain (dynRand.next() * 6.f * prm.dynInstability);
                l *= g; r *= g;
            }

            // dropouts
            bool trigger = false;
            if (prm.dropouts > 0.001f && dropLen == 0)
            {
                if (prm.dropoutSync && ctx.isPlaying && ctx.ppqValid)
                {
                    const long step = (long) std::floor ((ctx.ppq * ctx.samplesPerBeat() + i) / spStep);
                    if (step != lastStep) { lastStep = step; trigger = rng.uni() < prm.dropouts * 0.6f; }
                }
                else
                {
                    trigger = rng.uni() < (float) (prm.dropouts * 4.0 / fs);
                }
            }
            if (trigger)
            {
                dropLen = (int) ((0.01 + 0.08 * rng.uni()) * fs);
                if (prm.dropoutSync) dropLen = (int) std::min (spStep * 0.9, (double) dropLen * 2.0);
                dropPos = 0;
                dropDepth = 0.5f + 0.49f * rng.uni();
            }
            if (dropLen > 0)
            {
                const float t = (float) dropPos / (float) dropLen;
                const float s = std::sin ((float) dsp::kPi * t);
                const float g = 1.f - dropDepth * std::sqrt (s);
                l *= g; r *= g;
                if (++dropPos >= dropLen) dropLen = 0;
            }

            // damage: bit-depth and sample-rate erosion (TPDF dither controlled by Texture)
            if (crush > 0.001f)
            {
                holdPhase += holdInc;
                if (holdPhase >= 1.f)
                {
                    holdPhase -= 1.f;
                    const float d = dither * (rng.uni() - rng.uni());
                    holdL = std::round ((l + d) * levels) / levels;
                    holdR = std::round ((r + d) * levels) / levels;
                }
                l = holdL; r = holdR;
            }

            // noise artifacts: hiss + crackle
            if (prm.noise > 0.001f)
            {
                const float hiss = rng.bip() * 0.003f * prm.noise;
                float crackle = 0.f;
                if (rng.uni() < prm.noise * 0.0015f) crackle = rng.bip() * 0.4f * prm.noise;
                crackle = crackleLp.process (crackle) * 3.f;
                l += hiss + crackle;
                r += hiss * 0.8f + crackle;
            }

            L[i] = l; R[i] = r;
        }
    }

private:
    double fs = 48000.0;
    DegradationParams prm;
    dsp::SVF ageLp[2], decayLp[2];
    dsp::EnvelopeFollower env[2];
    dsp::SmoothRandom oxRand, dynRand;
    dsp::OnePoleLP crackleLp;
    dsp::Rng rng { 0xDE6Au };
    int dropLen = 0, dropPos = 0;
    long lastStep = -1;
    float dropDepth = 0.f, holdPhase = 0.f, holdL = 0.f, holdR = 0.f;
};

} // namespace tc::exp
