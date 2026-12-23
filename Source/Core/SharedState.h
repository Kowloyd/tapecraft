// Lock-free state shared between the audio thread (writer) and the GUI (reader).
// Only atomics; no locks, no allocation. Tearing across array elements is acceptable for visuals.
#pragma once
#include <atomic>
#include <array>
#include <cmath>
#include <juce_core/juce_core.h>
#include "Parameters.h"

namespace tc
{

inline void atomicMax (std::atomic<float>& a, float v) noexcept
{
    float prev = a.load (std::memory_order_relaxed);
    while (prev < v && ! a.compare_exchange_weak (prev, v, std::memory_order_relaxed)) {}
}

struct StereoMeter
{
    std::atomic<float> peakL { 0.f }, peakR { 0.f };   // max-hold, GUI resets via exchange(0)
    std::atomic<float> rmsL { 0.f }, rmsR { 0.f };     // smoothed RMS (linear)

    void push (const float* L, const float* R, int n, float rmsCoef) noexcept
    {
        float pl = 0.f, pr = 0.f;
        double sl = 0.0, sr = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const float l = std::abs (L[i]), r = std::abs (R[i]);
            pl = l > pl ? l : pl;
            pr = r > pr ? r : pr;
            sl += (double) L[i] * L[i];
            sr += (double) R[i] * R[i];
        }
        atomicMax (peakL, pl);
        atomicMax (peakR, pr);
        const float ml = (float) std::sqrt (sl / juce::jmax (1, n));
        const float mr = (float) std::sqrt (sr / juce::jmax (1, n));
        const float ol = rmsL.load (std::memory_order_relaxed), orr = rmsR.load (std::memory_order_relaxed);
        rmsL.store (ol + (ml - ol) * rmsCoef, std::memory_order_relaxed);
        rmsR.store (orr + (mr - orr) * rmsCoef, std::memory_order_relaxed);
    }
};

// Simple single-producer/single-consumer sample FIFO for GUI analysis (spectrum display).
template <int Size>
struct ScopeFifo
{
    std::array<float, Size> data {};
    std::atomic<int> writePos { 0 };

    void push (const float* x, int n) noexcept
    {
        int w = writePos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            data[(size_t) w] = x[i];
            w = (w + 1) % Size;
        }
        writePos.store (w, std::memory_order_release);
    }

    // Copies the most recent `n` samples (n <= Size) into dest, oldest first.
    void copyLatest (float* dest, int n) const noexcept
    {
        const int w = writePos.load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i)
            dest[i] = data[(size_t) ((w - n + i + Size * 2) % Size)];
    }
};

struct SharedState
{
    SharedState()
    {
        for (auto& m : modulatedNorm) m.store (-1.f);
    }

    // Normalized effective value of every modulated parameter (-1 = not modulated). Written per control block.
    std::array<std::atomic<float>, kNumParams> modulatedNorm;

    StereoMeter engineMeters[3];
    StereoMeter master;
    StereoMeter classicVU;

    std::atomic<bool>  clip { false };
    std::atomic<float> limiterGainReductionDb { 0.f };
    std::atomic<float> correlation { 1.f };

    std::array<std::atomic<float>, 8> modSourceValues {};    // bipolar -1..1

    static constexpr int kWaveSize = 256;
    std::array<std::atomic<float>, kWaveSize> expWave {};    // peak history of Experimental wet output
    std::atomic<int> expWavePos { 0 };

    ScopeFifo<4096> cinemaScope;                             // mono samples of Cinema wet output

    std::atomic<float> classicTransportSpeed { 1.f };        // 0..1 (tape stop visualisation)
    std::atomic<int>   latencySamples { 0 };
    std::atomic<float> cpuLoad { 0.f };
    std::atomic<int>   routingActiveMode { 0 };

    void pushExpWavePeak (float v) noexcept
    {
        int p = expWavePos.load (std::memory_order_relaxed);
        expWave[(size_t) p].store (v, std::memory_order_relaxed);
        expWavePos.store ((p + 1) % kWaveSize, std::memory_order_release);
    }
};

} // namespace tc
