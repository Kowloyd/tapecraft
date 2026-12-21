#include "MasterSection.h"

namespace tc
{
using namespace dsp;

void MasterSection::prepare (double sampleRate, int oversamplingIndex, int upstreamLatency)
{
    fs = sampleRate;
    reverb.prepare (fs);
    delay.prepare (fs);
    modulation.prepare (fs);
    spatial.prepare (fs);
    saturation.prepare (fs, oversamplingIndex);
    eq.prepare (fs);
    limiter.prepare (fs);
    for (auto& s : fx) { s.onRamp.prepare (fs, 0.03); s.ret.reset (fs, 0.03); s.onRamp.setImmediate (1.f); s.suspended = false; }
    satOn.prepare (fs, 0.02); eqOn.prepare (fs, 0.02); bypassRamp.prepare (fs, 0.02);
    satOn.setImmediate (1.f); eqOn.setImmediate (1.f); bypassRamp.setImmediate (0.f);
    masterGain.reset (fs, 0.03);
    totalLatency = upstreamLatency + getLatencySamples();
    for (auto& d : bypassDelay) d.prepare (totalLatency + 8);
    for (auto& d : satBypassDelay) d.prepare (saturation.getLatencySamples() + 8);
    rmsCoef = (float) (1.0 - std::exp (-(double) kControlBlock / (0.3 * fs)));
    reset();
}

void MasterSection::reset()
{
    reverb.reset(); delay.reset(); modulation.reset(); spatial.reset();
    saturation.reset(); eq.reset(); limiter.reset();
    for (auto& d : bypassDelay) d.reset();
    for (auto& d : satBypassDelay) d.reset();
    corrNum = corrL = corrR = 0.0;
}

bool MasterSection::runSlot (FxSlot& s, bool on, float returnLevel) noexcept
{
    s.onRamp.setTarget (on ? 1.f : 0.f);
    s.ret.setTargetValue (returnLevel);
    if (! on && s.onRamp.current() <= 0.f && ! s.onRamp.isRamping())
    {
        s.suspended = true;
        return false;
    }
    return true;
}

void MasterSection::process (float* L, float* R, const float* dryInL, const float* dryInR,
                             SendBuses& sends, int n, const ProcessContext& ctx) noexcept
{
    const auto& p = ctx.P();

    // ---- shared send buses
    const bool ons[4] = { p.flag (REV_ON), p.flag (DLY_ON), p.flag (MOD_ON), p.flag (SPC_ON) };
    const float rets[4] = { p[REV_MIX] * 0.1f, p[DLY_MIX] * 0.1f, p[MOD_MIX] * 0.1f, p[SPC_MIX] * 0.1f };
    reverb.update (p);
    delay.update (p, ctx);
    modulation.update (p, ctx);
    spatial.update (p);

    for (int b = 0; b < 4; ++b)
    {
        auto& s = fx[b];
        if (! runSlot (s, ons[b], rets[b]))
            continue;
        if (s.suspended)
        {
            switch (b) { case 0: reverb.reset(); break; case 1: delay.reset(); break; case 2: modulation.reset(); break; default: spatial.reset(); break; }
            s.suspended = false;
        }
        float* bl = sends.L[(size_t) b].data();
        float* br = sends.R[(size_t) b].data();
        switch (b)
        {
            case 0: reverb.process (bl, br, wetL.data(), wetR.data(), n); break;
            case 1: delay.process (bl, br, wetL.data(), wetR.data(), n); break;
            case 2: modulation.process (bl, br, wetL.data(), wetR.data(), n); break;
            default: spatial.process (bl, br, wetL.data(), wetR.data(), n); break;
        }
        for (int i = 0; i < n; ++i)
        {
            const float g = s.onRamp.next() * s.ret.getNextValue();
            L[i] += wetL[(size_t) i] * g;
            R[i] += wetR[(size_t) i] * g;
        }
    }

    // ---- inserts: Saturation (latency-compensated on/off crossfade) -> EQ
    saturation.update (p);
    satOn.setTarget (p.flag (SAT_ON) ? 1.f : 0.f);
    const int satLat = saturation.getLatencySamples();
    std::copy (L, L + n, tL.begin());
    std::copy (R, R + n, tR.begin());
    saturation.process (tL.data(), tR.data(), n);          // always runs: keeps latency constant
    for (int i = 0; i < n; ++i)
    {
        satBypassDelay[0].push (L[i]); satBypassDelay[1].push (R[i]);
        const float a = satOn.next();
        L[i] = satBypassDelay[0].readInt (satLat) * (1.f - a) + tL[(size_t) i] * a;
        R[i] = satBypassDelay[1].readInt (satLat) * (1.f - a) + tR[(size_t) i] * a;
    }

    eq.update (p);
    eqOn.setTarget (p.flag (EQ_ON) ? 1.f : 0.f);
    if (eqOn.current() > 0.f || eqOn.isRamping() || p.flag (EQ_ON))
    {
        std::copy (L, L + n, tL.begin());
        std::copy (R, R + n, tR.begin());
        eq.process (tL.data(), tR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            const float a = eqOn.next();
            L[i] += (tL[(size_t) i] - L[i]) * a;
            R[i] += (tR[(size_t) i] - R[i]) * a;
        }
    }

    // ---- master volume -> limiter
    masterGain.setTargetValue (dbToGain (p[MASTER_VOL]));
    for (int i = 0; i < n; ++i) { const float g = masterGain.getNextValue(); L[i] *= g; R[i] *= g; }

    bool clipped = false;
    for (int i = 0; i < n; ++i) clipped |= (std::abs (L[i]) > 1.f || std::abs (R[i]) > 1.f);

    limiter.setParams (p.flag (LIMITER_ON), p[LIMITER_CEIL], p[LIMITER_REL]);
    limiter.process (L, R, n);

    // ---- mono monitor
    if (p.flag (MONO_MON))
        for (int i = 0; i < n; ++i) { const float m = 0.5f * (L[i] + R[i]); L[i] = R[i] = m; }

    // ---- global bypass (crossfade to latency-aligned dry input)
    bypassRamp.setTarget (p.flag (GLOBAL_BYPASS) ? 1.f : 0.f);
    for (int i = 0; i < n; ++i)
    {
        bypassDelay[0].push (dryInL[i]);
        bypassDelay[1].push (dryInR[i]);
        const float b = bypassRamp.next();
        if (b > 0.f)
        {
            L[i] += (bypassDelay[0].readInt (totalLatency) - L[i]) * b;
            R[i] += (bypassDelay[1].readInt (totalLatency) - R[i]) * b;
        }
        L[i] = sanitize (L[i]);
        R[i] = sanitize (R[i]);
    }

    // ---- metering
    if (shared != nullptr)
    {
        shared->master.push (L, R, n, rmsCoef);
        bool postClip = false;
        for (int i = 0; i < n; ++i) postClip |= (std::abs (L[i]) > 0.999f || std::abs (R[i]) > 0.999f);
        if (postClip || (clipped && ! p.flag (LIMITER_ON))) shared->clip.store (true, std::memory_order_relaxed);
        shared->limiterGainReductionDb.store (limiter.getGainReductionDb(), std::memory_order_relaxed);

        double num = 0.0, el = 0.0, er = 0.0;
        for (int i = 0; i < n; ++i) { num += (double) L[i] * R[i]; el += (double) L[i] * L[i]; er += (double) R[i] * R[i]; }
        const double a = 0.05;
        corrNum += (num - corrNum) * a; corrL += (el - corrL) * a; corrR += (er - corrR) * a;
        const double den = std::sqrt (corrL * corrR);
        shared->correlation.store (den > 1.0e-12 ? (float) juce::jlimit (-1.0, 1.0, corrNum / den) : 1.f, std::memory_order_relaxed);
    }
}

} // namespace tc
