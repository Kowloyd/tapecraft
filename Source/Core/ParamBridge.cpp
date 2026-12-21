#include "ParamBridge.h"

namespace tc
{

void ParamBridge::attach (juce::AudioProcessorValueTreeState& apvts)
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& d = paramDef (i);
        params[(size_t) i] = apvts.getParameter (d.id);
        rawValues[(size_t) i] = apvts.getRawParameterValue (d.id);
        jassert (params[(size_t) i] != nullptr && rawValues[(size_t) i] != nullptr);
        morphable[(size_t) i] = isMorphable (i);
        for (auto& s : slots)
            s[(size_t) i].store (params[(size_t) i]->getDefaultValue());
    }
    for (auto& v : slotValid)
        v.store (false);
}

void ParamBridge::captureMorphSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    for (int i = 0; i < kNumParams; ++i)
        slots[(size_t) slot][(size_t) i].store (params[(size_t) i]->getValue());
    slotValid[(size_t) slot].store (true);
}

void ParamBridge::setMorphSlotValues (int slot, const std::vector<float>& normalized)
{
    slot = juce::jlimit (0, 1, slot);
    if ((int) normalized.size() != kNumParams)
        return;
    for (int i = 0; i < kNumParams; ++i)
        slots[(size_t) slot][(size_t) i].store (juce::jlimit (0.f, 1.f, normalized[(size_t) i]));
    slotValid[(size_t) slot].store (true);
}

std::vector<float> ParamBridge::getMorphSlotValues (int slot) const
{
    slot = juce::jlimit (0, 1, slot);
    std::vector<float> v ((size_t) kNumParams);
    for (int i = 0; i < kNumParams; ++i)
        v[(size_t) i] = slots[(size_t) slot][(size_t) i].load();
    return v;
}

void ParamBridge::clearMorphSlot (int slot)
{
    slotValid[(size_t) juce::jlimit (0, 1, slot)].store (false);
}

void ParamBridge::update (ParamValues& out, const float* modOffsets) const noexcept
{
    const bool morphOn = raw (MORPH_ON) >= 0.5f && slotValid[0].load (std::memory_order_relaxed)
                         && slotValid[1].load (std::memory_order_relaxed);
    const float m = juce::jlimit (0.f, 1.f, raw (MORPH_AMOUNT) + (modOffsets != nullptr ? modOffsets[MORPH_AMOUNT] : 0.f));

    for (int i = 0; i < kNumParams; ++i)
    {
        const size_t si = (size_t) i;
        const bool doMorph = morphOn && morphable[si];
        const float mod = modOffsets != nullptr ? modOffsets[si] : 0.f;

        if (! doMorph && mod == 0.f)
        {
            out.v[si] = rawValues[si]->load (std::memory_order_relaxed);
            continue;
        }

        auto* p = params[si];
        float n;
        if (doMorph)
        {
            const float a = slots[0][si].load (std::memory_order_relaxed);
            const float b = slots[1][si].load (std::memory_order_relaxed);
            const auto type = paramDef (i).type;
            if (type == ParamDef::Float || type == ParamDef::Int)
                n = a + (b - a) * m;
            else
                n = m < 0.5f ? a : b;
        }
        else
        {
            n = p->convertTo0to1 (rawValues[si]->load (std::memory_order_relaxed));
        }

        n = juce::jlimit (0.f, 1.f, n + mod);
        out.v[si] = p->convertFrom0to1 (n);
    }
}

} // namespace tc
