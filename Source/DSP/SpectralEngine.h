// SpectralEngine — STFT phase-vocoder texture processor (stereo).
// FFT 2048, hop 512 (75 % overlap), Hann analysis & synthesis windows.
// Latency: kSize samples on the processed (wet) stream. The engines using it mix this stream
// as a texture layer; the dry path is NOT delayed (documented design decision, see Documentation/LATENCY.md).
#pragma once
#include "DspCore.h"
#include <juce_dsp/juce_dsp.h>

namespace tc::dsp
{

struct SpectralSettings
{
    bool  freeze = false;
    float freezeMorph = 1.f;   // 0 = live spectrum, 1 = frozen spectrum
    float smear = 0.f;         // temporal magnitude averaging
    float shiftHz = 0.f;       // linear frequency shift
    float blur = 0.f;          // magnitude smoothing across bins
    float stretch = 1.f;       // harmonic stretch (bin k -> k * stretch)
    float decay = 0.f;         // peak-hold spectral sustain
    float resonance = 0.f;     // spectral peak emphasis
    float random = 0.f;        // magnitude & phase randomization
    float density = 1.f;       // fraction of bins kept
    float evolution = 0.f;     // slow per-bin amplitude movement
    float evolutionRate = 0.2f;
};

class SpectralEngine
{
public:
    static constexpr int kOrder = 11;
    static constexpr int kSize = 1 << kOrder;
    static constexpr int kHop = kSize / 4;
    static constexpr int kBins = kSize / 2 + 1;

    void prepare (double sampleRate);
    void reset();
    void setSettings (const SpectralSettings& s) noexcept { settings = s; }
    void process (float* L, float* R, int n) noexcept;     // in-place, wet only
    static constexpr int latency() noexcept { return kSize; }

    // Magnitude snapshot (for displays) — 64 log-spaced bands, written per frame.
    const float* displayBands() const noexcept { return bands.data(); }

private:
    struct Channel
    {
        std::vector<float> in, out, lastPhase, sumPhase, mag, freq, frozenMag, frozenFreq, smearMag, decayMag;
        int pos = 0;
    };

    void processFrame (Channel& c) noexcept;

    juce::dsp::FFT fft { kOrder };
    SpectralSettings settings;
    Channel ch[2];
    std::vector<float> window, fftBuf, workMag, workFreq, outMag, outFreq, prefix, binThreshold, evoPhase, evoRate;
    std::array<float, 64> bands {};
    double fs = 48000.0;
    float invScale = 1.f;
    int hopCounter = 0;
    bool frozenValid = false;
    Rng rng { 0x51A7u };
};

} // namespace tc::dsp
