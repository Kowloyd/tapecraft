// Master SATURATION (insert, oversampled): Tube, Transformer, Tape, Harmonic Exciter.
// Drive, bias (even harmonics), tone (post tilt), harmonics, asymmetry, output, mix.
// Dry path is latency-compensated for the oversampling filters.
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"
#include <juce_dsp/juce_dsp.h>

namespace tc
{

class SaturationFX
{
public:
    enum Mode { Tube, Transformer, Tape, Exciter };

    void prepare (double sr, int osIndex)
    {
        fs = sr;
        osIdx = juce::jlimit (0, 3, osIndex);
        if (osIdx > 0)
        {
            os = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) osIdx,
                    juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
            os->initProcessing ((size_t) kControlBlock);
            latency = (int) std::lround (os->getLatencyInSamples());
        }
        else
        {
            os.reset();
            latency = 0;
        }
        const double osFs = fs * (1 << osIdx);
        for (int c = 0; c < 2; ++c)
        {
            lfSplit[c].setCutoff (osFs, 220.0);
            hfSplit[c].setCutoff (osFs, 3000.0);
            dc[c].prepare (fs);
            dryDelay[c].prepare (latency + 8);
        }
        for (auto* s : { &driveSm, &outSm, &mixSm }) s->reset (fs, 0.03);
        reset();
    }
    void reset()
    {
        if (os) os->reset();
        for (int c = 0; c < 2; ++c) { lfSplit[c].reset(); hfSplit[c].reset(); dc[c].reset(); dryDelay[c].reset(); tilt[c].reset(); preEmph[c].reset(); deEmph[c].reset(); }
    }
    int getLatencySamples() const noexcept { return latency; }

    void update (const ParamValues& p) noexcept
    {
        mode = p.choice (SAT_MODE);
        driveSm.setTargetValue (dsp::dbToGain (p[SAT_DRIVE]));
        outSm.setTargetValue (dsp::dbToGain (p[SAT_OUT]));
        mixSm.setTargetValue (p[SAT_MIX] * 0.01f);
        bias = p[SAT_BIAS] * 0.5f;
        harm = p[SAT_HARM];
        asym = p[SAT_ASYM];
        const double osFs = fs * (1 << osIdx);
        for (int c = 0; c < 2; ++c)
        {
            tilt[c].setCoefs (dsp::Biquad::HighShelf, fs, 1500.0, 0.5, p[SAT_TONE] * 6.0);
            preEmph[c].setCoefs (dsp::Biquad::HighShelf, osFs, 3000.0, 0.7, 6.0);
            deEmph[c].setCoefs (dsp::Biquad::HighShelf, osFs, 3000.0, 0.7, -6.0);
        }
    }

    void process (float* L, float* R, int n) noexcept
    {
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            dryDelay[0].push (L[i]); dryDelay[1].push (R[i]);
            dryL[(size_t) i] = dryDelay[0].readInt (latency);
            dryR[(size_t) i] = dryDelay[1].readInt (latency);
            gains[(size_t) i] = driveSm.getNextValue();
        }

        auto shapeBlock = [this] (float* d, int c, int len, int factor)
        {
            for (int i = 0; i < len; ++i)
                d[i] = shape (d[i] * gains[(size_t) (i / factor)], c);
        };

        if (os)
        {
            juce::dsp::AudioBlock<float> block (ch, 2, (size_t) n);
            auto up = os->processSamplesUp (block);
            const int factor = 1 << osIdx;
            for (int c = 0; c < 2; ++c) shapeBlock (up.getChannelPointer ((size_t) c), c, (int) up.getNumSamples(), factor);
            os->processSamplesDown (block);
        }
        else
        {
            for (int c = 0; c < 2; ++c) shapeBlock (ch[c], c, n, 1);
        }

        for (int i = 0; i < n; ++i)
        {
            const float o = outSm.getNextValue(), m = mixSm.getNextValue();
            const float comp = 1.f / std::sqrt (std::max (1.f, gains[(size_t) i]));
            const float wl = tilt[0].process (dc[0].process (L[i])) * comp * o;
            const float wr = tilt[1].process (dc[1].process (R[i])) * comp * o;
            L[i] = dryL[(size_t) i] + (wl - dryL[(size_t) i]) * m;
            R[i] = dryR[(size_t) i] + (wr - dryR[(size_t) i]) * m;
        }
    }

private:
    float shape (float x, int c) noexcept
    {
        const float b = bias + asym * 0.3f;
        auto core = [b] (float v) { return dsp::fastTanh (v + b) - dsp::fastTanh (b); };
        switch (mode)
        {
            case Tube:
            {
                float y = core (x);
                y += harm * 0.25f * (y * y - 0.33f * y * y * y);          // added 2nd/3rd order colour
                return y;
            }
            case Transformer:
            {
                const float lf = lfSplit[c].process (x);
                const float rest = x - lf;
                return core (lf * (1.5f + harm)) / (1.5f + harm) * 1.2f + rest + 0.1f * harm * core (rest);
            }
            case Tape:
            {
                const float e = preEmph[c].process (x);
                const float y = (2.f / (float) dsp::kPi) * std::atan (e * (1.f + harm) + b * 0.5f);
                return deEmph[c].process (y);
            }
            default: // Exciter: harmonics generated from the HF band only
            {
                const float hp = x - hfSplit[c].process (x);
                return x + harm * 0.6f * core (hp * 3.f) + (1.f - harm) * 0.f;
            }
        }
    }

    double fs = 48000.0;
    int osIdx = 1, latency = 0, mode = Tube;
    float bias = 0.f, harm = 0.3f, asym = 0.2f;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    dsp::OnePoleLP lfSplit[2], hfSplit[2];
    dsp::Biquad tilt[2], preEmph[2], deEmph[2];
    dsp::DCBlocker dc[2];
    dsp::DelayLine dryDelay[2];
    juce::SmoothedValue<float> driveSm, outSm, mixSm;
    std::array<float, kControlBlock> dryL {}, dryR {}, gains {};
};

} // namespace tc
