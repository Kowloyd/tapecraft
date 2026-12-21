// MASTER EQ (insert): low cut, low shelf, low-mid bell, high-mid bell, high shelf, high cut, tilt.
// Parameters are smoothed at control rate before coefficient updates (zipper-free automation).
#pragma once
#include "../DSP/DspCore.h"
#include "../Core/ProcessContext.h"

namespace tc
{

class MasterEQ
{
public:
    static constexpr int kBands = 8;

    void prepare (double sr) { fs = sr; first = true; reset(); }
    void reset() { for (auto& c : bands) for (auto& b : c) b.reset(); }

    void update (const ParamValues& p) noexcept
    {
        const int ids[] = { EQ_LOWFREQ, EQ_LOWGAIN, EQ_LMFREQ, EQ_LMGAIN, EQ_LMQ, EQ_HMFREQ, EQ_HMGAIN, EQ_HMQ,
                            EQ_HIFREQ, EQ_HIGAIN, EQ_LOWCUT, EQ_HICUT, EQ_TILT };
        constexpr int nIds = (int) (sizeof (ids) / sizeof (ids[0]));
        const float a = first ? 1.f : 0.25f;
        for (int k = 0; k < nIds; ++k) sm[k] += (p[ids[k]] - sm[k]) * a;
        first = false;

        lowCutOn = sm[10] > 10.5f;
        highCutOn = sm[11] < 21900.f;
        for (int c = 0; c < 2; ++c)
        {
            auto& b = bands[c];
            if (lowCutOn) b[0].setCoefs (dsp::Biquad::HighPass, fs, sm[10], 0.707); else b[0].setIdentity();
            b[1].setCoefs (dsp::Biquad::LowShelf, fs, sm[0], 0.707, sm[1]);
            b[2].setCoefs (dsp::Biquad::Peak, fs, sm[2], sm[4], sm[3]);
            b[3].setCoefs (dsp::Biquad::Peak, fs, sm[5], sm[7], sm[6]);
            b[4].setCoefs (dsp::Biquad::HighShelf, fs, sm[8], 0.707, sm[9]);
            if (highCutOn) b[5].setCoefs (dsp::Biquad::LowPass, fs, std::min ((double) sm[11], fs * 0.45), 0.707); else b[5].setIdentity();
            b[6].setCoefs (dsp::Biquad::LowShelf, fs, 1000.0, 0.5, -sm[12] * 0.5);
            b[7].setCoefs (dsp::Biquad::HighShelf, fs, 1000.0, 0.5, sm[12] * 0.5);
        }
    }

    void process (float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            for (int k = 0; k < kBands; ++k) { l = bands[0][k].process (l); r = bands[1][k].process (r); }
            L[i] = l; R[i] = r;
        }
    }

private:
    double fs = 48000.0;
    dsp::Biquad bands[2][kBands];
    float sm[13] {};
    bool first = true, lowCutOn = false, highCutOn = false;
};

} // namespace tc
