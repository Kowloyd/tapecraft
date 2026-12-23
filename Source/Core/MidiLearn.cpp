#include "MidiLearn.h"

namespace tc
{

MidiLearn::MidiLearn (ParamBridge& b) : bridge (b)
{
    for (auto& m : map) m.store (-1);
    for (auto& c : cc) c.store (0.f);
    startTimerHz (60);
}

MidiLearn::~MidiLearn() { stopTimer(); }

void MidiLearn::unlearn (int paramIndex) noexcept
{
    for (auto& m : map)
        if (m.load() == paramIndex) m.store (-1);
}

void MidiLearn::clearAll() noexcept
{
    for (auto& m : map) m.store (-1);
}

int MidiLearn::ccForParam (int paramIndex) const noexcept
{
    for (int i = 0; i < 128; ++i)
        if (map[(size_t) i].load() == paramIndex) return i;
    return -1;
}

void MidiLearn::processMidi (const juce::MidiBuffer& midi) noexcept
{
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isProgramChange())
        {
            pendingProgram.store (msg.getProgramChangeNumber(), std::memory_order_relaxed);
            continue;
        }
        if (! msg.isController()) continue;
        const int num = msg.getControllerNumber();
        const float val = (float) msg.getControllerValue() / 127.f;
        cc[(size_t) num].store (val, std::memory_order_relaxed);

        const int learn = learnTarget.load (std::memory_order_relaxed);
        if (learn >= 0)
        {
            for (auto& m : map) { int expected = learn; m.compare_exchange_strong (expected, -1); }
            map[(size_t) num].store (learn);
            learnTarget.store (-1);
        }

        const int target = map[(size_t) num].load (std::memory_order_relaxed);
        if (target >= 0)
        {
            int s1, n1, s2, n2;
            fifo.prepareToWrite (1, s1, n1, s2, n2);
            if (n1 > 0) { fifoParam[(size_t) s1] = target; fifoValue[(size_t) s1] = val; }
            else if (n2 > 0) { fifoParam[(size_t) s2] = target; fifoValue[(size_t) s2] = val; }
            fifo.finishedWrite (n1 + n2);
        }
    }
}

void MidiLearn::timerCallback()
{
    const int program = pendingProgram.exchange (-1);
    if (program >= 0 && onProgramChange) onProgramChange (program);

    int s1, n1, s2, n2;
    const int ready = fifo.getNumReady();
    if (ready == 0) return;
    fifo.prepareToRead (ready, s1, n1, s2, n2);
    auto apply = [this] (int start, int num)
    {
        for (int i = 0; i < num; ++i)
            if (auto* p = bridge.parameter (fifoParam[(size_t) (start + i)]))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (fifoValue[(size_t) (start + i)]);
                p->endChangeGesture();
            }
    };
    apply (s1, n1);
    apply (s2, n2);
    fifo.finishedRead (n1 + n2);
}

juce::ValueTree MidiLearn::toValueTree() const
{
    juce::ValueTree v ("MIDIMAP");
    for (int i = 0; i < 128; ++i)
    {
        const int p = map[(size_t) i].load();
        if (p >= 0)
        {
            juce::ValueTree e ("CC");
            e.setProperty ("cc", i, nullptr);
            e.setProperty ("param", paramDef (p).id, nullptr);
            v.appendChild (e, nullptr);
        }
    }
    return v;
}

void MidiLearn::fromValueTree (const juce::ValueTree& v)
{
    clearAll();
    for (const auto& e : v)
    {
        const int c = (int) e.getProperty ("cc", -1);
        const int p = findParamIndex (e.getProperty ("param").toString());
        if (c >= 0 && c < 128 && p >= 0) map[(size_t) c].store (p);
    }
}

} // namespace tc
