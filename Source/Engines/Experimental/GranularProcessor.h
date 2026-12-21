// GranularProcessor — circular-buffer granular tape processor.
//  * 6 s stereo circular buffer, fixed allocation (bounded memory)
//  * up to 48 simultaneous grains, preallocated voice pool
//  * size, density, position, scatter, pitch, pitch randomisation, reverse, texture (envelope hardness),
//    randomisation, stereo spread, feedback into the buffer, freeze (continuous), tempo sync,
//    selectable envelope (Hann/Tukey/Triangle/Expo) with crossfade (taper) control
//  * read pointers are clamped so a grain can never cross the write head (no discontinuities)
#pragma once
#include "../../DSP/DspCore.h"
#include "../../Core/ProcessContext.h"

namespace tc::exp
{

struct GranularParams
{
    float sizeMs = 120, density = 0.7f, position = 0.2f, scatter = 0.5f, pitchSemis = 0, pitchRandom = 0;
    bool reverse = false;
    float texture = 0.4f, random = 0.3f, spread = 0.5f, freeze = 0, feedback = 0, xfade = 0.5f;
    int envelope = 0;
    bool sync = false;
    int division = 10;
};

class GranularProcessor
{
public:
    static constexpr int kMaxGrains = 48;
    static constexpr float kBufferSeconds = 6.f;

    void prepare (double sr);
    void reset();
    void setParams (const GranularParams& p) noexcept { prm = p; }
    void process (float* L, float* R, int n, const ProcessContext& ctx) noexcept; // in: input, out: grains (wet)

private:
    struct Grain
    {
        bool active = false;
        double pos = 0.0, inc = 1.0;
        int length = 0, age = 0;
        float gl = 0.f, gr = 0.f;
    };

    void spawn() noexcept;
    float envelope (float t) const noexcept;
    float readBuf (const std::vector<float>& b, double pos) const noexcept;

    double fs = 48000.0;
    GranularParams prm;
    std::vector<float> bufL, bufR;
    int size = 0, mask = 0, writePos = 0;
    std::array<Grain, kMaxGrains> grains {};
    double countdown = 0.0;
    float fbL = 0.f, fbR = 0.f;
    long lastSyncStep = -1;
    dsp::Rng rng { 0x6A41u };
    dsp::Ramp outGain;
};

} // namespace tc::exp
