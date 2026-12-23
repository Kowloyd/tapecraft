// MidiLearn — CC -> parameter mapping with Learn / Unlearn.
// Audio thread: reads CC events, stores raw CC values (for the mod matrix), completes pending
// learn requests and pushes (param, value) pairs into a lock-free FIFO.
// Message thread (Timer): applies queued values with setValueNotifyingHost (host-visible automation).
#pragma once
#include "Parameters.h"
#include "ParamBridge.h"
#include <atomic>

namespace tc
{

class MidiLearn : private juce::Timer
{
public:
    explicit MidiLearn (ParamBridge& b);
    ~MidiLearn() override;

    // ---- message thread
    void startLearning (int paramIndex) noexcept { learnTarget.store (paramIndex); }
    void cancelLearning() noexcept { learnTarget.store (-1); }
    int  learningParam() const noexcept { return learnTarget.load(); }
    void unlearn (int paramIndex) noexcept;
    void clearAll() noexcept;
    int  ccForParam (int paramIndex) const noexcept;
    juce::ValueTree toValueTree() const;
    void fromValueTree (const juce::ValueTree& v);

    // ---- audio thread
    void processMidi (const juce::MidiBuffer& midi) noexcept;
    const std::array<std::atomic<float>, 128>& ccValues() const noexcept { return cc; }

    // MIDI Program Change -> called on the message thread with the program number (0..127).
    std::function<void (int)> onProgramChange;

private:
    void timerCallback() override;

    ParamBridge& bridge;
    std::array<std::atomic<int>, 128> map;
    std::array<std::atomic<float>, 128> cc;
    std::atomic<int> learnTarget { -1 };
    std::atomic<int> pendingProgram { -1 };

    static constexpr int kFifo = 512;
    juce::AbstractFifo fifo { kFifo };
    std::array<int, kFifo> fifoParam {};
    std::array<float, kFifo> fifoValue {};
};

} // namespace tc
