#include "SessionTools.h"

namespace tc
{

void SessionTools::selectSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abStates[abSlot] = apvts.copyState();
    abSlot = slot;
    if (abStates[abSlot].isValid())
        apvts.replaceState (abStates[abSlot].createCopy());
}

void SessionTools::copyAToB()
{
    abStates[0] = apvts.copyState();
    abStates[1] = abStates[0].createCopy();
}

bool SessionTools::inScope (int index, Scope s)
{
    const auto sec = paramDef (index).section;
    switch (s)
    {
        case Scope::Classic:       return sec == Section::Classic || index == CL_LEVEL || index == CL_PAN || index == CL_WIDTH;
        case Scope::Experimental:  return sec == Section::Experimental || index == EX_LEVEL || index == EX_PAN || index == EX_WIDTH;
        case Scope::Cinema:        return sec == Section::Cinema || sec == Section::CinemaLayers || index == CI_LEVEL || index == CI_PAN || index == CI_WIDTH;
        case Scope::MasterEffects: return sec == Section::Reverb || sec == Section::Delay || sec == Section::Modulation
                                       || sec == Section::Spatial || sec == Section::Saturation || sec == Section::EQ || sec == Section::Sends;
        case Scope::Everything:    return true;
    }
    return false;
}

void SessionTools::setNormalized (int index, float v)
{
    if (auto* p = bridge.parameter (index))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.f, 1.f, v));
        p->endChangeGesture();
    }
}

void SessionTools::randomize (Scope scope, float amount, bool mutate)
{
    amount = juce::jlimit (0.f, 1.f, amount);
    undoState = apvts.copyState();
    for (int i = 0; i < kNumParams; ++i)
    {
        if (! isRandomizable (i) || isLocked (i) || ! inScope (i, scope)) continue;
        auto* p = bridge.parameter (i);
        if (p == nullptr) continue;
        const float cur = p->getValue();
        const float cap = randomizeSafeMax (i);
        const auto type = paramDef (i).type;
        float v = cur;

        if (type == ParamDef::Choice || type == ParamDef::Bool)
        {
            const float prob = mutate ? amount * 0.25f : amount * 0.6f;
            if (random.nextFloat() < prob) v = random.nextFloat();
        }
        else if (mutate)
        {
            v = cur + (random.nextFloat() * 2.f - 1.f) * amount * 0.2f;
        }
        else
        {
            v = cur + (random.nextFloat() - cur) * amount;
        }
        v = juce::jlimit (0.f, cap, v);
        // keep cap only as a ceiling if the current value already exceeds it
        if (cur > cap && v >= cap) v = juce::jmin (cur, v);
        setNormalized (i, v);
    }
}

void SessionTools::undo()
{
    if (! undoState.isValid()) return;
    auto redo = apvts.copyState();
    apvts.replaceState (undoState.createCopy());
    undoState = redo;   // undo toggles between the two most recent states
}

void SessionTools::setLocked (int paramIndex, bool locked)
{
    if (locked) locks.add (paramIndex); else locks.removeValue (paramIndex);
}

void SessionTools::saveTo (juce::ValueTree& parent) const
{
    juce::ValueTree t ("SESSION");
    juce::StringArray lockIds;
    for (int i : locks) lockIds.add (paramDef (i).id);
    t.setProperty ("locks", lockIds.joinIntoString (","), nullptr);
    t.setProperty ("abSlot", abSlot, nullptr);
    t.setProperty ("intensity", intensity, nullptr);
    for (int s = 0; s < 2; ++s)
    {
        if (bridge.hasMorphSlot (s))
        {
            // stored by parameter ID so snapshots survive future parameter additions
            const auto v = bridge.getMorphSlotValues (s);
            juce::StringArray items;
            for (int i = 0; i < kNumParams; ++i)
                items.add (juce::String (paramDef (i).id) + "=" + juce::String (v[(size_t) i], 6));
            t.setProperty (s == 0 ? "morphA" : "morphB", items.joinIntoString (";"), nullptr);
        }
    }
    parent.appendChild (t, nullptr);
}

void SessionTools::loadFrom (const juce::ValueTree& parent)
{
    auto t = parent.getChildWithName ("SESSION");
    if (! t.isValid()) return;
    locks.clear();
    for (const auto& id : juce::StringArray::fromTokens (t.getProperty ("locks").toString(), ",", ""))
    {
        const int idx = findParamIndex (id);
        if (idx >= 0) locks.add (idx);
    }
    abSlot = juce::jlimit (0, 1, (int) t.getProperty ("abSlot", 0));
    intensity = (float) t.getProperty ("intensity", 0.5f);
    for (int s = 0; s < 2; ++s)
    {
        const auto key = s == 0 ? "morphA" : "morphB";
        if (! t.hasProperty (key)) { bridge.clearMorphSlot (s); continue; }
        std::vector<float> v ((size_t) kNumParams);
        for (int i = 0; i < kNumParams; ++i)
            v[(size_t) i] = bridge.parameter (i) != nullptr ? bridge.parameter (i)->getDefaultValue() : 0.f;
        for (const auto& item : juce::StringArray::fromTokens (t.getProperty (key).toString(), ";", ""))
        {
            const int idx = findParamIndex (item.upToFirstOccurrenceOf ("=", false, false));
            if (idx >= 0) v[(size_t) idx] = item.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
        }
        bridge.setMorphSlotValues (s, v);
    }
}

} // namespace tc
