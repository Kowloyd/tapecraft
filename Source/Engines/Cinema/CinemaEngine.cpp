#include "CinemaEngine.h"

namespace tc
{
using namespace dsp;

void CinemaEngine::prepare (double sampleRate, int)
{
    fs = sampleRate;
    layers.prepare (fs);
    sustain.prepare (fs);
    evolution.prepare (fs);
    spectral.prepare (fs);
    space.prepare (fs);
    modeXfade.prepare (fs, 0.06);
    motionLfo.prepare (fs, 4242u);
    motionLfo.setShape (LFO::Sine);
    for (auto* s : { &outGain, &mixAmt, &spaceAmt, &genBlend }) s->reset (fs, 0.05);
    reset();
}

void CinemaEngine::reset()
{
    layers.reset();
    sustain.reset();
    evolution.reset();
    spectral.reset();
    space.reset();
    motionLfo.reset();
    modeXfade.setImmediate (1.f);
}

void CinemaEngine::resetGenerator (int mode)
{
    switch (mode)
    {
        case 0: case 2: layers.reset(); break;
        case 1: sustain.reset(); break;
        case 3: spectral.reset(); break;
        default: break;
    }
}

void CinemaEngine::runGenerator (int mode, const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
{
    switch (mode)
    {
        case 0:
        case 2:
        {
            layers.process (inL, inR, outL, outR, n);
            for (int i = 0; i < n; ++i) { outL[i] += inL[i] * 0.5f; outR[i] += inR[i] * 0.5f; }
            break;
        }
        case 1:
        {
            sustain.process (inL, inR, outL, outR, n);
            for (int i = 0; i < n; ++i)
            {
                outL[i] = inL[i] * (1.f - sustainAmt) + outL[i] * sustainAmt;
                outR[i] = inR[i] * (1.f - sustainAmt) + outR[i] * sustainAmt;
            }
            break;
        }
        case 3:
        {
            std::copy (inL, inL + n, outL);
            std::copy (inR, inR + n, outR);
            spectral.process (outL, outR, n);
            for (int i = 0; i < n; ++i)
            {
                outL[i] = inL[i] * (1.f - specAmt) + outL[i] * specAmt * 1.4f;
                outR[i] = inR[i] * (1.f - specAmt) + outR[i] * specAmt * 1.4f;
            }
            break;
        }
        default:
            std::copy (inL, inL + n, outL);
            std::copy (inR, inR + n, outR);
            break;
    }
}

void CinemaEngine::process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
{
    const auto& p = ctx.P();
    const int mode = p.choice (CI_MODE);
    if (mode != currentMode)
    {
        previousMode = currentMode;
        currentMode = mode;
        const bool sharesGenerator = (previousMode == 0 || previousMode == 2) && (currentMode == 0 || currentMode == 2);
        if (sharesGenerator)
        {
            previousMode = currentMode;   // same layer generator: only the evolution depth changes (smoothed)
        }
        else
        {
            resetGenerator (currentMode);
            modeXfade.setImmediate (0.f);
            modeXfade.setTarget (1.f);
        }
    }

    // ---- evolution
    float inPeak = 0.f;
    for (int i = 0; i < n; ++i) inPeak = std::max (inPeak, std::max (std::abs (L[i]), std::abs (R[i])));
    cinema::EvolutionParams ep;
    ep.depth = p[CI_EVOL]; ep.rate = p[CI_EVRATE]; ep.randomness = p[CI_EVRAND]; ep.envelope = p[CI_EVENV];
    ep.durationSec = p[CI_EVDUR]; ep.morph = p[CI_EVMORPH]; ep.shape = p.choice (CI_EVSHAPE);
    ep.sync = p.flag (CI_EVSYNC); ep.syncBarsIdx = p.choice (CI_EVDIV);
    evolution.setParams (ep);
    evolution.advance (n, inPeak, ctx);
    float evo[4] = { evolution.out (0), evolution.out (1), evolution.out (2), evolution.out (3) };

    // ---- generators
    const float texture = p[CI_TEXTURE];
    cinema::LayerParams lp[4];
    for (int l = 0; l < 4; ++l)
    {
        const int b = CI_L1_ON + l * (CI_L2_ON - CI_L1_ON);
        lp[l].on = p.flag (b); lp[l].level = p[b + 1]; lp[l].pan = p[b + 2]; lp[l].width = p[b + 3];
        lp[l].timeMs = p[b + 4]; lp[l].pitch = p[b + 5]; lp[l].density = p[b + 6]; lp[l].feedback = p[b + 7]; lp[l].filter = p[b + 8];
    }
    layers.setParams (lp, evo, currentMode == 2 ? 3.f : 1.f, texture);

    cinema::SustainParams sp;
    sp.feedback = p[CI_SUSFB]; sp.density = juce::jlimit (0.f, 1.f, 0.3f + 0.7f * texture);
    sp.decay = p[CI_SUSDECAY]; sp.movement = juce::jlimit (0.f, 1.f, p[CI_HARMMOV] * (1.f + evo[1]));
    sp.size = 0.4f + 1.1f * p[CI_SIZE] * 0.01f; sp.freeze = p.flag (CI_FREEZE);
    sustain.setParams (sp);
    sustainAmt = p[CI_SUSTAIN];

    SpectralSettings ss;
    ss.freeze = p.flag (CI_SPFREEZE) || p.flag (CI_FREEZE);
    ss.freezeMorph = p[CI_SPMORPH];
    ss.evolution = p[CI_SPEVOL]; ss.evolutionRate = 0.05f + p[CI_EVRATE];
    ss.blur = p[CI_SPDIFF]; ss.stretch = p[CI_SPSTRETCH];
    ss.shiftHz = p[CI_SPMOVE] * 120.f * evo[2];
    ss.density = juce::jlimit (0.f, 1.f, p[CI_SPDENS] * (0.6f + 0.4f * (1.f - texture * 0.5f)));
    ss.smear = 0.3f + 0.6f * texture;
    spectral.setSettings (ss);
    specAmt = p[CI_SPMIX];

    // ---- cinematic space
    FDNReverb::Settings rs;
    const float size = p[CI_SIZE] * 0.01f;
    rs.size = juce::jlimit (0.3f, 2.5f, 0.4f + 2.0f * size * (1.f + 0.15f * evo[0]));
    rs.decaySec = p[CI_DECAY];
    rs.damping = juce::jlimit (0.f, 1.f, p[CI_DAMP] + 0.2f * evo[3] + 0.3f * p[CI_DEPTH]);
    rs.diffusion = p[CI_DIFFUSE];
    rs.density = p[CI_DENSITY];
    rs.modDepth = juce::jlimit (0.f, 1.f, p[CI_MOD] * (1.f + 0.5f * evo[1]));
    rs.modRate = 0.2f + 1.2f * p[CI_MOD];
    rs.width = 0.2f + 1.2f * p[CI_FIELD];
    rs.predelayMs = p[CI_PREDELAY] + 40.f * p[CI_DEPTH];
    rs.early = p[CI_EARLY] * (1.f - 0.7f * p[CI_DEPTH]);
    rs.late = p[CI_LATE] * (0.6f + 0.4f * p[CI_DEPTH]);
    rs.inputLowpass = 20000.f - 14000.f * p[CI_DEPTH];
    rs.lowCut = 40.f;
    rs.highCut = 18000.f;
    rs.freeze = p.flag (CI_FREEZE);
    space.setSettings (rs);

    spaceAmt.setTargetValue (p[CI_SPACE]);
    outGain.setTargetValue (dbToGain (p[CI_OUTPUT]));
    mixAmt.setTargetValue (p[CI_MIX] * 0.01f);
    motionLfo.setRateHz (0.03 + 0.4 * p[CI_MOTION] * (1.0 + 0.5 * evo[2]));
    const float motion = p[CI_MOTION];

    // ---- processing
    std::copy (L, L + n, dryL.begin());
    std::copy (R, R + n, dryR.begin());

    if (modeXfade.isRamping() && previousMode != currentMode)
    {
        runGenerator (previousMode, L, R, pL.data(), pR.data(), n);
        runGenerator (currentMode, L, R, gL.data(), gR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            const float t = modeXfade.next();
            gL[(size_t) i] = pL[(size_t) i] + (gL[(size_t) i] - pL[(size_t) i]) * t;
            gR[(size_t) i] = pR[(size_t) i] + (gR[(size_t) i] - pR[(size_t) i]) * t;
        }
    }
    else
    {
        runGenerator (currentMode, L, R, gL.data(), gR.data(), n);
    }

    space.process (gL.data(), gR.data(), sL.data(), sR.data(), n);

    for (int i = 0; i < n; ++i)
    {
        const float sa = spaceAmt.getNextValue();
        float wl = gL[(size_t) i] * (1.f - sa) + sL[(size_t) i] * sa * 2.0f;
        float wr = gR[(size_t) i] * (1.f - sa) + sR[(size_t) i] * sa * 2.0f;

        // movement: slow stereo rotation of the wet field
        if (motion > 0.001f)
        {
            const float ang = motionLfo.next() * motion * 0.6f;
            const float c = std::cos (ang), s = std::sin (ang);
            const float nl = wl * c - wr * s, nr = wl * s + wr * c;
            wl = nl; wr = nr;
        }

        const float g = outGain.getNextValue();
        const float m = mixAmt.getNextValue();
        wl *= g; wr *= g;
        mono[(size_t) i] = 0.5f * (wl + wr);
        L[i] = sanitize (dryL[(size_t) i] + (wl - dryL[(size_t) i]) * m);
        R[i] = sanitize (dryR[(size_t) i] + (wr - dryR[(size_t) i]) * m);
    }
    if (shared != nullptr) shared->cinemaScope.push (mono.data(), n);
}

} // namespace tc
