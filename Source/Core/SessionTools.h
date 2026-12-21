// SessionTools — A/B comparison, Randomize / Mutate (scoped, intensity, parameter locks, undo)
// and Morph slot capture. Message thread only.
#pragma once
#include "Parameters.h"
#include "ParamBridge.h"

namespace tc
{

class SessionTools
{
public:
    enum class Scope { Classic, Experimental, Cinema, MasterEffects, Everything };

    SessionTools (juce::AudioProcessorValueTreeState& s, ParamBridge& b) : apvts (s), bridge (b) {}

    // ---- A/B
    int  activeSlot() const noexcept { return abSlot; }
    void selectSlot (int slot);          // stores current into the active slot, loads the other
    void copyAToB();

    // ---- Randomize / Mutate
    void randomize (Scope scope, float intensity, bool mutate);
    bool canUndo() const noexcept { return undoState.isValid(); }
    void undo();
    void setLocked (int paramIndex, bool locked);
    bool isLocked (int paramIndex) const noexcept { return locks.contains (paramIndex); }
    float intensity = 0.5f;

    // ---- Morph
    void storeMorphA() { bridge.captureMorphSlot (0); }
    void storeMorphB() { bridge.captureMorphSlot (1); }

    // ---- persistence of locks / A-B / morph slots
    void saveTo (juce::ValueTree& parent) const;
    void loadFrom (const juce::ValueTree& parent);

private:
    static bool inScope (int index, Scope s);
    void setNormalized (int index, float v);

    juce::AudioProcessorValueTreeState& apvts;
    ParamBridge& bridge;
    juce::ValueTree abStates[2];
    int abSlot = 0;
    juce::ValueTree undoState;
    juce::SortedSet<int> locks;
    juce::Random random;
};

} // namespace tc
