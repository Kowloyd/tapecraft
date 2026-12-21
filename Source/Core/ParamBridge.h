// ParamBridge — real-time-safe transfer of parameter state into the audio thread.
//   raw host/GUI value  ->  Morph (A/B snapshot interpolation)  ->  Modulation offsets  ->  ParamValues
// Morph snapshots are arrays of atomics written by the message thread and read lock-free by audio.
#pragma once
#include "ProcessContext.h"
#include <atomic>

namespace tc
{

class ParamBridge
{
public:
    void attach (juce::AudioProcessorValueTreeState& apvts);

    // ---- message thread ----
    void captureMorphSlot (int slot);            // 0 = A, 1 = B: copies current normalized values
    void setMorphSlotValues (int slot, const std::vector<float>& normalized);
    std::vector<float> getMorphSlotValues (int slot) const;
    bool hasMorphSlot (int slot) const noexcept { return slotValid[(size_t) juce::jlimit (0, 1, slot)].load(); }
    void clearMorphSlot (int slot);

    // ---- any thread ----
    float raw (int index) const noexcept { return rawValues[(size_t) index]->load (std::memory_order_relaxed); }
    juce::RangedAudioParameter* parameter (int index) const noexcept { return params[(size_t) index]; }

    // ---- audio thread ----
    // modOffsets: normalized offsets per parameter (nullptr = none). Writes effective plain values.
    void update (ParamValues& out, const float* modOffsets) const noexcept;

private:
    std::array<juce::RangedAudioParameter*, kNumParams> params {};
    std::array<std::atomic<float>*, kNumParams> rawValues {};
    std::array<bool, kNumParams> morphable {};
    std::array<std::array<std::atomic<float>, kNumParams>, 2> slots;
    std::array<std::atomic<bool>, 2> slotValid {};
};

} // namespace tc
