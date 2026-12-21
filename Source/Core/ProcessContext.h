#pragma once
#include "Parameters.h"
#include <array>
#include <cmath>

namespace tc
{

// Effective (morphed + modulated) plain parameter values for one control block.
struct ParamValues
{
    std::array<float, kNumParams> v {};

    float operator[] (int i) const noexcept { return v[(size_t) i]; }
    int   choice (int i) const noexcept     { return (int) std::lround (v[(size_t) i]); }
    bool  flag (int i) const noexcept       { return v[(size_t) i] >= 0.5f; }
};

struct ProcessContext
{
    const ParamValues* p = nullptr;
    double sampleRate = 44100.0;
    double bpm = 120.0;
    double ppq = 0.0;          // ppq position at the start of this control block
    bool   ppqValid = false;
    bool   isPlaying = false;
    bool   transportJustStarted = false;
    int    numSamples = 0;

    const ParamValues& P() const noexcept { return *p; }
    double samplesPerBeat() const noexcept { return sampleRate * 60.0 / (bpm < 20.0 ? 20.0 : bpm); }
    double divisionSamples (int divIndex) const noexcept { return divisionBeats (divIndex) * samplesPerBeat(); }
    double divisionHz (int divIndex) const noexcept { return sampleRate / divisionSamples (divIndex); }
};

} // namespace tc
