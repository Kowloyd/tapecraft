#pragma once
#include "../Core/ProcessContext.h"
#include "../DSP/DspCore.h"

namespace tc
{

// Common interface of the three independent processing engines.
// process() works in-place on a stereo control block (n <= kControlBlock) and returns the
// engine's complete output (internal dry/wet and output gain included).
class EngineBase
{
public:
    virtual ~EngineBase() = default;
    virtual void prepare (double sampleRate, int oversamplingIndex) = 0;
    virtual void reset() = 0;
    virtual void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept = 0;
    virtual int getLatencySamples() const noexcept { return 0; }
};

} // namespace tc
