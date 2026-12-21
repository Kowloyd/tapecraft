// Master REVERB (shared send bus). Seven characters built on one FDN with mode-specific voicing.
#pragma once
#include "../DSP/FDNReverb.h"
#include "../Core/ProcessContext.h"

namespace tc
{

class ReverbFX
{
public:
    void prepare (double sr) { fs = sr; fdn.prepare (sr); }
    void reset() { fdn.reset(); }

    void update (const ParamValues& p) noexcept
    {
        struct Voice { float sizeMul, sizeBase, dampAdd, erLevel, lowCut, highCut, inLp, decayMul, shimmer; bool infinite; };
        static const Voice v[] = {
            //  sizeMul sizeBase damp  ER    lowCut highCut  inLP     decay shim  inf
            { 0.10f, 0.35f,  -0.15f, 0.10f, 120.f, 16000.f, 20000.f, 1.0f, 0.f,  false },   // Vintage Plate
            { 0.08f, 0.30f,   0.00f, 0.55f,  80.f, 14000.f, 16000.f, 0.6f, 0.f,  false },   // Studio Room
            { 0.20f, 0.80f,   0.00f, 0.30f,  60.f, 15000.f, 18000.f, 1.4f, 0.f,  false },   // Large Hall
            { 0.20f, 0.90f,   0.30f, 0.25f,  50.f,  6000.f,  7000.f, 1.6f, 0.f,  false },   // Dark Hall
            { 0.18f, 0.70f,  -0.10f, 0.15f, 200.f, 18000.f, 20000.f, 1.5f, 0.45f, false },  // Shimmer
            { 0.22f, 0.90f,   0.10f, 0.10f,  60.f, 14000.f, 16000.f, 1.0f, 0.f,  true  },   // Infinite
            { 0.24f, 1.00f,   0.05f, 0.35f,  40.f, 17000.f, 18000.f, 2.0f, 0.1f, false },   // Cinematic Space
        };
        const auto& m = v[juce::jlimit (0, 6, p.choice (REV_MODE))];
        dsp::FDNReverb::Settings s;
        s.size = juce::jlimit (0.3f, 2.5f, m.sizeBase + m.sizeMul * p[REV_TIME]);
        s.decaySec = p[REV_DECAY] * m.decayMul;
        s.damping = juce::jlimit (0.f, 1.f, p[REV_DAMP] + m.dampAdd);
        s.diffusion = p[REV_DIFF];
        s.density = p[REV_DENSITY];
        s.modDepth = p[REV_MOD];
        s.modRate = 0.25f + 0.8f * p[REV_MOD];
        s.width = p[REV_WIDTH];
        s.predelayMs = p[REV_PREDELAY];
        s.early = m.erLevel;
        s.late = 1.f;
        s.lowCut = m.lowCut;
        s.highCut = m.highCut;
        s.inputLowpass = m.inLp;
        s.shimmer = m.shimmer;
        s.infinite = m.infinite;
        fdn.setSettings (s);
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        fdn.process (inL, inR, outL, outR, n);
    }

private:
    double fs = 48000.0;
    dsp::FDNReverb fdn;
};

} // namespace tc
