#include "SpectralEngine.h"

namespace tc::dsp
{

void SpectralEngine::prepare (double sampleRate)
{
    fs = sampleRate;
    window.resize (kSize);
    for (int i = 0; i < kSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * (float) std::cos (kTwoPi * i / kSize);

    fftBuf.assign ((size_t) kSize * 2, 0.f);
    workMag.assign (kBins, 0.f);  workFreq.assign (kBins, 0.f);
    outMag.assign (kBins, 0.f);   outFreq.assign (kBins, 0.f);
    prefix.assign (kBins + 1, 0.f);
    binThreshold.resize (kBins);
    evoPhase.resize (kBins);
    evoRate.resize (kBins);
    Rng r (0xC0FFEEu);
    for (int k = 0; k < kBins; ++k)
    {
        binThreshold[(size_t) k] = r.uni();
        evoPhase[(size_t) k] = r.uni() * (float) kTwoPi;
        evoRate[(size_t) k] = 0.3f + 1.4f * r.uni();
    }

    for (auto& c : ch)
    {
        c.in.assign (kSize, 0.f);
        c.out.assign (kSize, 0.f);
        for (auto* v : { &c.lastPhase, &c.sumPhase, &c.mag, &c.freq, &c.frozenMag, &c.frozenFreq, &c.smearMag, &c.decayMag })
            v->assign (kBins, 0.f);
    }

    // Calibrate the FFT round-trip gain (independent of the JUCE FFT backend's scaling convention).
    std::fill (fftBuf.begin(), fftBuf.end(), 0.f);
    fftBuf[0] = 1.f;
    fft.performRealOnlyForwardTransform (fftBuf.data(), false);
    fft.performRealOnlyInverseTransform (fftBuf.data());
    invScale = std::abs (fftBuf[0]) > 1.0e-9f ? 1.f / fftBuf[0] : 1.f;
    reset();
}

void SpectralEngine::reset()
{
    for (auto& c : ch)
    {
        std::fill (c.in.begin(), c.in.end(), 0.f);
        std::fill (c.out.begin(), c.out.end(), 0.f);
        for (auto* v : { &c.lastPhase, &c.sumPhase, &c.mag, &c.freq, &c.frozenMag, &c.frozenFreq, &c.smearMag, &c.decayMag })
            std::fill (v->begin(), v->end(), 0.f);
        c.pos = 0;
    }
    hopCounter = 0;
    frozenValid = false;
    bands.fill (0.f);
}

void SpectralEngine::process (float* L, float* R, int n) noexcept
{
    float* io[2] = { L, R };
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < 2; ++c)
        {
            auto& C = ch[c];
            C.in[(size_t) C.pos] = io[c][i];
            io[c][i] = C.out[(size_t) C.pos];
            C.out[(size_t) C.pos] = 0.f;
        }
        ch[0].pos = ch[1].pos = (ch[0].pos + 1) & (kSize - 1);

        if (++hopCounter >= kHop)
        {
            hopCounter = 0;
            processFrame (ch[0]);       // a freeze request is captured by both channels
            processFrame (ch[1]);       // in the same frame (frozenValid still false here)
            frozenValid = settings.freeze;

            const float evoInc = (float) (kTwoPi * settings.evolutionRate * kHop / fs);
            for (int k = 0; k < kBins; ++k)
            {
                evoPhase[(size_t) k] += evoInc * evoRate[(size_t) k];
                if (evoPhase[(size_t) k] > (float) kTwoPi) evoPhase[(size_t) k] -= (float) kTwoPi;
            }
        }
    }
}

void SpectralEngine::processFrame (Channel& c) noexcept
{
    const auto& s = settings;
    const int N = kSize;
    const float expected = (float) (kTwoPi * kHop / N);

    // ---------------- analysis ----------------
    for (int j = 0; j < N; ++j)
        fftBuf[(size_t) j] = c.in[(size_t) ((c.pos + j) & (N - 1))] * window[(size_t) j];
    std::fill (fftBuf.begin() + N, fftBuf.end(), 0.f);
    fft.performRealOnlyForwardTransform (fftBuf.data(), true);

    for (int k = 0; k < kBins; ++k)
    {
        const float re = fftBuf[(size_t) (2 * k)], im = fftBuf[(size_t) (2 * k + 1)];
        const float m = std::sqrt (re * re + im * im);
        const float ph = std::atan2 (im, re);
        float delta = ph - c.lastPhase[(size_t) k] - expected * (float) k;
        delta -= (float) kTwoPi * std::round (delta / (float) kTwoPi);
        c.lastPhase[(size_t) k] = ph;
        c.mag[(size_t) k] = m;
        c.freq[(size_t) k] = (float) k + delta / expected;       // instantaneous frequency in bins
    }

    const bool freezeNow = s.freeze;
    if (freezeNow && ! frozenValid)
    {
        c.frozenMag = c.mag;
        c.frozenFreq = c.freq;
    }

    const float morph = (freezeNow ? clampf (s.freezeMorph, 0.f, 1.f) : 0.f);
    const float smearA = clampf (s.smear, 0.f, 1.f) * 0.97f;
    const float decayCoef = 0.5f + 0.495f * clampf (s.decay, 0.f, 1.f);

    for (int k = 0; k < kBins; ++k)
    {
        const size_t sk = (size_t) k;
        float m = c.mag[sk] + (c.frozenMag[sk] - c.mag[sk]) * morph;
        float f = morph > 0.5f ? c.frozenFreq[sk] : c.freq[sk];

        c.smearMag[sk] = c.smearMag[sk] * smearA + m * (1.f - smearA);
        m = c.smearMag[sk];

        if (s.decay > 0.001f)
        {
            c.decayMag[sk] = std::max (m, c.decayMag[sk] * decayCoef);
            m = c.decayMag[sk];
        }
        else
        {
            c.decayMag[sk] = m;
        }

        if (s.evolution > 0.001f)
            m *= std::max (0.f, 1.f + 0.9f * s.evolution * std::sin (evoPhase[sk]));

        if (s.density < 0.999f)
        {
            const float t = binThreshold[sk];
            const float keep = clampf ((s.density - t) * 12.f + 0.5f, 0.f, 1.f);
            m *= keep;
        }

        if (s.random > 0.001f)
            m *= std::max (0.f, 1.f + 0.8f * s.random * rng.bip());

        workMag[sk] = m;
        workFreq[sk] = f;
    }

    // spectral blur
    const int blurR = (int) (clampf (s.blur, 0.f, 1.f) * 24.f);
    if (blurR > 0)
    {
        prefix[0] = 0.f;
        for (int k = 0; k < kBins; ++k) prefix[(size_t) k + 1] = prefix[(size_t) k] + workMag[(size_t) k];
        for (int k = 0; k < kBins; ++k)
        {
            const int a = std::max (0, k - blurR), b = std::min (kBins - 1, k + blurR);
            workMag[(size_t) k] = (prefix[(size_t) b + 1] - prefix[(size_t) a]) / (float) (b - a + 1);
        }
    }

    // spectral resonance (peak emphasis, energy-preserving)
    if (s.resonance > 0.001f)
    {
        prefix[0] = 0.f;
        double e0 = 0.0, e1 = 0.0;
        for (int k = 0; k < kBins; ++k) { prefix[(size_t) k + 1] = prefix[(size_t) k] + workMag[(size_t) k]; e0 += (double) workMag[(size_t) k] * workMag[(size_t) k]; }
        const float ex = 1.5f * s.resonance;
        for (int k = 0; k < kBins; ++k)
        {
            const int a = std::max (0, k - 8), b = std::min (kBins - 1, k + 8);
            const float mean = (prefix[(size_t) b + 1] - prefix[(size_t) a]) / (float) (b - a + 1) + 1.0e-9f;
            float m = workMag[(size_t) k] * std::pow (clampf (workMag[(size_t) k] / mean, 0.f, 50.f), ex);
            workMag[(size_t) k] = m;
            e1 += (double) m * m;
        }
        const float norm = e1 > 1.0e-20 ? (float) std::sqrt (e0 / e1) : 0.f;
        for (auto& m : workMag) m *= norm;
    }

    // remap: harmonic stretch + frequency shift
    const float stretch = clampf (s.stretch, 0.25f, 4.f);
    const float shiftBins = s.shiftHz * (float) N / (float) fs;
    const bool identity = std::abs (stretch - 1.f) < 1.0e-4f && std::abs (shiftBins) < 1.0e-3f && morph < 0.5f && s.random < 0.001f;

    std::fill (outMag.begin(), outMag.end(), 0.f);
    if (identity)
    {
        outMag = workMag;
        outFreq = workFreq;
    }
    else
    {
        std::fill (outFreq.begin(), outFreq.end(), 0.f);
        for (int k = 1; k < kBins; ++k)
        {
            const float nk = (float) k * stretch + shiftBins;
            const int idx = (int) std::lround (nk);
            if (idx <= 0 || idx >= kBins - 1) continue;
            outMag[(size_t) idx] += workMag[(size_t) k];
            outFreq[(size_t) idx] = workFreq[(size_t) k] * stretch + shiftBins;
        }
    }

    // ---------------- synthesis ----------------
    for (int k = 0; k < kBins; ++k)
    {
        const size_t sk = (size_t) k;
        float ph;
        if (identity)
        {
            ph = c.lastPhase[sk];
            c.sumPhase[sk] = ph;
        }
        else
        {
            c.sumPhase[sk] += expected * outFreq[sk];
            if (s.random > 0.001f) c.sumPhase[sk] += s.random * (float) kPi * rng.bip();
            c.sumPhase[sk] = std::fmod (c.sumPhase[sk], (float) kTwoPi);
            ph = c.sumPhase[sk];
        }
        fftBuf[2 * sk]     = outMag[sk] * std::cos (ph);
        fftBuf[2 * sk + 1] = outMag[sk] * std::sin (ph);
    }
    for (int k = kBins; k < N; ++k)
    {
        fftBuf[(size_t) (2 * k)]     =  fftBuf[(size_t) (2 * (N - k))];
        fftBuf[(size_t) (2 * k + 1)] = -fftBuf[(size_t) (2 * (N - k) + 1)];
    }
    fft.performRealOnlyInverseTransform (fftBuf.data());

    const float g = invScale / 1.5f;     // Hann^2 overlap-add sum at 75 % overlap = 1.5
    for (int j = 0; j < N; ++j)
        c.out[(size_t) ((c.pos + j) & (N - 1))] += sanitize (fftBuf[(size_t) j] * window[(size_t) j] * g);

    // display bands (log spaced)
    if (&c == &ch[0])
    {
        for (int b = 0; b < 64; ++b)
        {
            const int k0 = (int) (2.0 * std::pow (kBins / 2.0, b / 64.0));
            const int k1 = std::max (k0 + 1, (int) (2.0 * std::pow (kBins / 2.0, (b + 1) / 64.0)));
            float acc = 0.f;
            for (int k = k0; k < std::min (k1, kBins); ++k) acc = std::max (acc, outMag[(size_t) k]);
            bands[(size_t) b] = acc;
        }
    }
}

} // namespace tc::dsp
