#include "ModMatrix.h"

namespace tc
{

void ModMatrix::prepare (double sr)
{
    fs = sr;
    lfo1.prepare (sr, 101u);
    lfo2.prepare (sr, 202u);
    rnd.prepare (sr, 303u);
    reset();
}

void ModMatrix::reset()
{
    lfo1.reset(); lfo2.reset();
    shPhase = 0.0; shValue = 0.f; envIn = envMix = 0.f;
    active = false;
    touchedCount = 0;
}

void ModMatrix::process (const ParamBridge& raw, const ProcessContext& ctx, float inputPeak, float mixPeak,
                         const std::array<std::atomic<float>, 128>& ccValues, float* offsets, int n,
                         SharedState* shared) noexcept
{
    // clear only what was written last block
    for (int k = 0; k < touchedCount; ++k) offsets[touched[(size_t) k]] = 0.f;
    touchedCount = 0;

    auto rawf = [&raw] (int i) { return raw.raw (i); };
    auto rawc = [&raw] (int i) { return (int) std::lround (raw.raw (i)); };

    // ---- sources
    auto setupLfo = [&] (dsp::LFO& l, int rateId, int shapeId, int syncId, int divId)
    {
        l.setShape (rawc (shapeId));
        if (rawf (syncId) >= 0.5f)
        {
            const int div = rawc (divId);
            l.setRateHz (ctx.divisionHz (div));
            if (ctx.isPlaying && ctx.ppqValid) l.setPhase (ctx.ppq / divisionBeats (div));
        }
        else
        {
            l.setRateHz (rawf (rateId));
        }
    };
    setupLfo (lfo1, LFO1_RATE, LFO1_SHAPE, LFO1_SYNC, LFO1_DIV);
    setupLfo (lfo2, LFO2_RATE, LFO2_SHAPE, LFO2_SYNC, LFO2_DIV);

    float src[kNumSources];
    src[0] = lfo1.advance (n);
    src[1] = lfo2.advance (n);
    rnd.setRate (rawf (RND_RATE));
    src[2] = rnd.advance (n);
    shPhase += rawf (SH_RATE) * n / fs;
    if (shPhase >= 1.0) { shPhase -= std::floor (shPhase); shValue = shRng.bip(); }
    src[3] = shValue;

    const double blockSec = (double) n / fs;
    const float att = (float) (1.0 - std::exp (-blockSec / (rawf (ENV_ATTACK) * 0.001)));
    const float rel = (float) (1.0 - std::exp (-blockSec / (rawf (ENV_RELEASE) * 0.001)));
    envMix += (mixPeak > envMix ? att : rel) * (mixPeak - envMix);
    envIn  += (inputPeak > envIn ? att : rel) * (inputPeak - envIn);
    src[4] = dsp::clampf (envMix, 0.f, 1.f) * 2.f - 1.f;
    src[5] = dsp::clampf (envIn, 0.f, 1.f) * 2.f - 1.f;
    src[6] = ctx.ppqValid ? (float) (std::fmod (ctx.ppq, 4.0) / 4.0) * 2.f - 1.f : 0.f;
    src[7] = 0.f; // per-slot CC below

    if (shared != nullptr)
        for (int s = 0; s < kNumSources; ++s) shared->modSourceValues[(size_t) s].store (src[s], std::memory_order_relaxed);

    // ---- slots
    const auto& dests = modDestinations();
    active = false;
    constexpr int stride = MM2_ON - MM1_ON;
    for (int slot = 0; slot < kNumModSlots; ++slot)
    {
        const int b = MM1_ON + slot * stride;
        if (rawf (b) < 0.5f) continue;
        const int srcIdx = juce::jlimit (0, kNumSources - 1, rawc (b + 1));
        const int dstChoice = juce::jlimit (0, (int) dests.size() - 1, rawc (b + 2));
        const int dst = dests[(size_t) dstChoice];
        if (dst < 0) continue;
        const float amt = rawf (b + 3);
        const bool unipolar = rawc (b + 4) == 1;
        float v = src[srcIdx];
        if (srcIdx == 7)
        {
            const int cc = juce::jlimit (0, 127, rawc (b + 5));
            v = ccValues[(size_t) cc].load (std::memory_order_relaxed) * 2.f - 1.f;
        }
        if (unipolar) v = 0.5f * (v + 1.f);
        if (offsets[dst] == 0.f) touched[(size_t) touchedCount++] = dst;
        offsets[dst] += v * amt;
        active = true;
    }
}

} // namespace tc
