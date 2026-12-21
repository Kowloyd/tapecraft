#include "Router.h"

namespace tc
{

static constexpr int kSerialOrders[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
// Hybrid: { first, a, b, last } — first < 0 means "parallel(a,b) -> last"; last < 0 means "first -> parallel(a,b)"
static constexpr int kHybrid[6][4] = { { 0, 1, 2, -1 }, { 1, 0, 2, -1 }, { 2, 0, 1, -1 },
                                       { -1, 0, 1, 2 }, { -1, 0, 2, 1 }, { -1, 1, 2, 0 } };

void Router::prepare (double sampleRate)
{
    fs = sampleRate;
    totalLatency = 0;
    for (int i = 0; i < kNumEngines; ++i)
    {
        auto& s = slots[i];
        s.engine = engines[i];
        jassert (s.engine != nullptr);
        s.latency = s.engine->getLatencySamples();
        totalLatency += s.latency;
        s.strip.prepare (fs);
        s.active.prepare (fs, 0.02);
        for (auto& d : s.through) d.prepare (s.latency + 8);
    }
    for (auto& s : slots) for (auto& d : s.align) d.prepare (totalLatency + 8);
    for (auto& d : dryAlign) d.prepare (totalLatency + 8);
    for (auto& d : pad) d.prepare (totalLatency + 8);
    routeFade.prepare (fs, 0.008);
    dryGain.prepare (fs, 0.02);
    norm.reset (fs, 0.03);
    rmsCoef = (float) (1.0 - std::exp (-(double) kControlBlock / (0.3 * fs)));
    reset();
}

void Router::reset()
{
    for (auto& s : slots)
    {
        for (auto& d : s.through) d.reset();
        for (auto& d : s.align) d.reset();
        s.active.setImmediate (1.f);
        s.suspended = false;
    }
    for (auto& d : dryAlign) d.reset();
    for (auto& d : pad) d.reset();
    routeFade.setImmediate (1.f);
    dryGain.setImmediate (0.f);
    norm.setCurrentAndTargetValue (1.f);
    switching = false;
}

void Router::clearAlignment() noexcept
{
    for (auto& s : slots) { for (auto& d : s.align) d.reset(); for (auto& d : s.through) d.reset(); }
    for (auto& d : dryAlign) d.reset();
    for (auto& d : pad) d.reset();
}

bool Router::isAudible (int idx, const ParamValues& p) const noexcept
{
    const bool anySolo = p.flag (CL_SOLO) || p.flag (EX_SOLO) || p.flag (CI_SOLO);
    const auto& ids = engineParams (idx);
    return ! p.flag (ids.mute) && (! anySolo || p.flag (ids.solo));
}

int Router::topologyLatency (const Topology& t) const noexcept
{
    const int l0 = slots[0].latency, l1 = slots[1].latency, l2 = slots[2].latency;
    switch (t.mode)
    {
        case 1: return l0 + l1 + l2;
        case 2:
        {
            const auto* h = kHybrid[juce::jlimit (0, 5, t.hybrid)];
            const int par = std::max (slots[h[1]].latency, slots[h[2]].latency);
            return par + (h[0] >= 0 ? slots[h[0]].latency : slots[h[3]].latency);
        }
        default: return std::max (l0, std::max (l1, l2));
    }
}

void Router::runEngine (int idx, float* L, float* R, int n, const ProcessContext& ctx) noexcept
{
    auto& s = slots[idx];
    // `s.active` target already set by the caller
    if (s.active.getTarget() <= 0.f && s.active.current() <= 0.f && ! s.active.isRamping())
    {
        s.suspended = true;
        std::fill (L, L + n, 0.f);
        std::fill (R, R + n, 0.f);
        std::fill (s.gain.begin(), s.gain.begin() + n, 0.f);
        return;
    }
    if (s.suspended)
    {
        s.engine->reset();         // fresh state after suspension (no stale tails)
        s.suspended = false;
    }
    s.engine->process (L, R, n, ctx);
    for (int i = 0; i < n; ++i) s.gain[(size_t) i] = s.active.next();
}

int Router::processParallel (const int* idx, int count, const float* inL, const float* inR, float* outL, float* outR,
                             SendBuses& sends, int n, const ProcessContext& ctx) noexcept
{
    const auto& p = ctx.P();
    int subMax = 0, audibleCount = 0;
    for (int k = 0; k < count; ++k)
    {
        subMax = std::max (subMax, slots[idx[k]].latency);
        if (p.flag (engineParams (idx[k]).on) && isAudible (idx[k], p)) ++audibleCount;
    }
    // Unity Sum: N^-0.75 — between coherent (1/N) and uncorrelated (1/sqrt N) summation
    norm.setTargetValue (p.flag (MIX_UNITY) ? std::pow ((float) std::max (1, audibleCount), -0.75f) : 1.f);
    dryGain.setTarget (audibleCount == 0 ? 1.f : 0.f);

    std::fill (outL, outL + n, 0.f);
    std::fill (outR, outR + n, 0.f);

    for (int k = 0; k < count; ++k)
    {
        const int i = idx[k];
        auto& s = slots[i];
        const auto& ids = engineParams (i);
        std::copy (inL, inL + n, s.L.begin());
        std::copy (inR, inR + n, s.R.begin());
        s.strip.update (p, ids, isAudible (i, p));
        s.strip.applyInputGain (s.L.data(), s.R.data(), n);
        s.active.setTarget (p.flag (ids.on) ? 1.f : 0.f);
        runEngine (i, s.L.data(), s.R.data(), n, ctx);
        s.strip.process (s.L.data(), s.R.data(), n, s.gain.data(), sends,
                         shared != nullptr ? &shared->engineMeters[i] : nullptr, rmsCoef);

        const int d = subMax - s.latency;
        for (int j = 0; j < n; ++j)
        {
            s.align[0].push (s.L[(size_t) j]);
            s.align[1].push (s.R[(size_t) j]);
            outL[j] += s.align[0].readInt (d);
            outR[j] += s.align[1].readInt (d);
        }
    }

    for (int j = 0; j < n; ++j)
    {
        const float g = norm.getNextValue();
        dryAlign[0].push (inL[j]);
        dryAlign[1].push (inR[j]);
        const float dg = dryGain.next();
        outL[j] = outL[j] * g + dryAlign[0].readInt (subMax) * dg;
        outR[j] = outR[j] * g + dryAlign[1].readInt (subMax) * dg;
    }
    return subMax;
}

void Router::processSerialSlot (int i, float* L, float* R, SendBuses& sends, int n, const ProcessContext& ctx) noexcept
{
    const auto& p = ctx.P();
    auto& s = slots[i];
    const auto& ids = engineParams (i);

    // bypass path (latency matched)
    for (int j = 0; j < n; ++j)
    {
        s.through[0].push (L[j]);
        s.through[1].push (R[j]);
        tmpL[(size_t) j] = s.through[0].readInt (s.latency);
        tmpR[(size_t) j] = s.through[1].readInt (s.latency);
    }

    std::copy (L, L + n, s.L.begin());
    std::copy (R, R + n, s.R.begin());
    s.strip.update (p, ids, true);
    s.strip.applyInputGain (s.L.data(), s.R.data(), n);
    s.active.setTarget (p.flag (ids.on) && isAudible (i, p) ? 1.f : 0.f);
    runEngine (i, s.L.data(), s.R.data(), n, ctx);
    s.strip.processSerial (s.L.data(), s.R.data(), n, sends,
                           shared != nullptr ? &shared->engineMeters[i] : nullptr, rmsCoef, s.gain.data());

    for (int j = 0; j < n; ++j)
    {
        const float g = s.gain[(size_t) j];
        L[j] = s.L[(size_t) j] + tmpL[(size_t) j] * (1.f - g);
        R[j] = s.R[(size_t) j] + tmpR[(size_t) j] * (1.f - g);
    }
}

void Router::process (const float* inL, const float* inR, float* outL, float* outR,
                      SendBuses& sends, int n, const ProcessContext& ctx) noexcept
{
    const auto& p = ctx.P();
    Topology t { p.choice (ROUTING_MODE), p.choice (SERIAL_ORDER), p.choice (HYBRID_TOPO) };
    if (t != current)
    {
        if (! switching) { switching = true; routeFade.setTarget (0.f); }
        pending = t;
    }
    else if (switching && ! (pending != current))
    {
        switching = false;
        routeFade.setTarget (1.f);
    }
    if (switching && routeFade.current() <= 0.f && ! routeFade.isRamping())
    {
        current = pending;
        clearAlignment();
        switching = false;
        routeFade.setTarget (1.f);
    }
    if (shared != nullptr) shared->routingActiveMode.store (current.mode, std::memory_order_relaxed);

    int lat = 0;
    switch (current.mode)
    {
        case 1: // SERIAL
        {
            std::copy (inL, inL + n, accL.begin());
            std::copy (inR, inR + n, accR.begin());
            const auto* order = kSerialOrders[juce::jlimit (0, 5, current.order)];
            for (int k = 0; k < 3; ++k)
                processSerialSlot (order[k], accL.data(), accR.data(), sends, n, ctx);
            lat = topologyLatency (current);
            break;
        }
        case 2: // HYBRID
        {
            const auto* h = kHybrid[juce::jlimit (0, 5, current.hybrid)];
            const int par[2] = { h[1], h[2] };
            if (h[0] >= 0)
            {
                std::copy (inL, inL + n, bL.begin());
                std::copy (inR, inR + n, bR.begin());
                processSerialSlot (h[0], bL.data(), bR.data(), sends, n, ctx);
                processParallel (par, 2, bL.data(), bR.data(), accL.data(), accR.data(), sends, n, ctx);
            }
            else
            {
                processParallel (par, 2, inL, inR, accL.data(), accR.data(), sends, n, ctx);
                processSerialSlot (h[3], accL.data(), accR.data(), sends, n, ctx);
            }
            lat = topologyLatency (current);
            break;
        }
        default: // PARALLEL
        {
            const int all[3] = { 0, 1, 2 };
            lat = processParallel (all, 3, inL, inR, accL.data(), accR.data(), sends, n, ctx);
            break;
        }
    }

    const int d = juce::jlimit (0, totalLatency, totalLatency - lat);
    for (int j = 0; j < n; ++j)
    {
        pad[0].push (accL[(size_t) j]);
        pad[1].push (accR[(size_t) j]);
        const float g = routeFade.next();
        outL[j] = pad[0].readInt (d) * g;
        outR[j] = pad[1].readInt (d) * g;
    }
    // sends also follow the routing fade
    if (routeFade.current() < 1.f || routeFade.isRamping())
        for (int b = 0; b < SendBuses::kNumBuses; ++b)
            for (int j = 0; j < n; ++j) { sends.L[(size_t) b][(size_t) j] *= routeFade.current(); sends.R[(size_t) b][(size_t) j] *= routeFade.current(); }
}

} // namespace tc
