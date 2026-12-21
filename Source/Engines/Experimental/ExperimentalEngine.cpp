#include "ExperimentalEngine.h"

namespace tc
{
using namespace dsp;

void ExperimentalEngine::prepare (double sampleRate, int)
{
    fs = sampleRate;
    degradation.prepare (fs);
    instability.prepare (fs);
    granular.prepare (fs);
    glitch.prepare (fs);
    looper.prepare (fs);
    feedback.prepare (fs);
    spectral.prepare (fs);
    tapeStop.prepare (fs, 1.0f, 4.2f);
    modeXfade.prepare (fs, 0.03);
    latency = lowLatency ? 0 : instability.latencySamples() + tapeStop.baseDelaySamples();
    for (auto& d : dryDelay) d.prepare (latency + 8);
    for (auto* s : { &outGain, &mixAmt, &specMix }) s->reset (fs, 0.03);
    reset();
}

void ExperimentalEngine::reset()
{
    degradation.reset();
    instability.reset();
    granular.reset();
    glitch.reset();
    looper.reset();
    feedback.reset();
    spectral.reset();
    tapeStop.reset();
    for (auto& d : dryDelay) d.reset();
    modeXfade.setImmediate (1.f);
}

void ExperimentalEngine::runCore (int mode, float* L, float* R, int n, const ProcessContext& ctx) noexcept
{
    switch (mode)
    {
        case 0: granular.process (L, R, n, ctx); break;
        case 1: glitch.process (L, R, n, ctx); break;
        default: break;   // Degrade / Feedback: core is the (already degraded) signal itself
    }
}

void ExperimentalEngine::process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
{
    const auto& p = ctx.P();
    const int mode = p.choice (EX_MODE);
    if (mode != currentMode)
    {
        previousMode = currentMode;
        currentMode = mode;
        modeXfade.setImmediate (0.f);
        modeXfade.setTarget (1.f);
    }

    // ---- parameters
    exp::DegradationParams dp;
    dp.age = p[EX_AGE]; dp.oxidation = p[EX_OXID]; dp.dropouts = p[EX_DROPS]; dp.damage = p[EX_DAMAGE];
    dp.freqDecay = p[EX_FDECAY]; dp.dynInstability = p[EX_DYNINST]; dp.noise = p[EX_NOISE];
    dp.texture = p[EX_TEXTURE]; dp.dropoutSync = p.flag (EX_DROPSYNC); dp.crusherFull = mode == 2;
    degradation.setParams (dp);

    exp::InstabilityParams ip;
    ip.wow = p[EX_WOW]; ip.flutter = p[EX_FLUTTER]; ip.drift = p[EX_DRIFT]; ip.randomSpeed = p[EX_RSPEED];
    ip.oscillation = p[EX_OSC]; ip.resonance = p[EX_MRES]; ip.pitchInstability = p[EX_PINST];
    ip.irregularity = p[EX_IRREG]; ip.lfoShape = p.choice (EX_LFOSHAPE); ip.lfoRate = p[EX_LFORATE];
    ip.lfoDepth = p[EX_LFODEPTH]; ip.lfoSync = p.flag (EX_LFOSYNC); ip.lfoDiv = p.choice (EX_LFODIV);
    instability.setParams (ip);

    exp::GranularParams gp;
    gp.sizeMs = p[EX_GSIZE]; gp.density = p[EX_GDENS]; gp.position = p[EX_GPOS]; gp.scatter = p[EX_GSCAT];
    gp.pitchSemis = p[EX_PITCH]; gp.pitchRandom = p[EX_PRAND]; gp.reverse = p.flag (EX_REVERSE);
    gp.texture = p[EX_TEXTURE]; gp.random = p[EX_RANDOM]; gp.spread = p[EX_GSPREAD]; gp.freeze = p[EX_FREEZE];
    gp.feedback = p[EX_GFB]; gp.xfade = p[EX_GXFADE]; gp.envelope = p.choice (EX_GENV);
    gp.sync = p.flag (EX_GSYNC); gp.division = p.choice (EX_GDIV);
    granular.setParams (gp);

    glitch.setParams (p.choice (EX_GLDIV), p.choice (EX_GLREPEATS), p[EX_RANDOM], p[EX_PITCH], p.flag (EX_REVERSE), p[EX_TEXTURE]);

    const float loopLen = p.flag (EX_LOOPSYNC) ? (float) ctx.divisionSamples (p.choice (EX_LOOPDIV))
                                               : p[EX_LOOPLEN] * 0.001f * (float) fs;
    const bool loopRev = p.flag (EX_LOOPREV) || (p.flag (EX_REVERSE) && mode != 0);
    looper.setParams (p.flag (EX_LOOP_ON), loopLen, p[EX_LOOPPOS], p.choice (EX_LOOPSPEED), loopRev, p[EX_LOOPXF], p.flag (EX_INFINITE));

    exp::FeedbackParams fp;
    fp.amount = p[EX_FEEDBACK]; fp.timeMs = p[EX_FBTIME]; fp.tone = p[EX_FBTONE]; fp.saturation = p[EX_FBSAT];
    fp.filterHz = p[EX_FBFILT]; fp.modulation = p[EX_FBMOD];
    fp.diffusion = juce::jlimit (0.f, 1.f, p[EX_FBDIFF] + (mode == 3 ? 0.4f * p[EX_TEXTURE] : 0.f));
    fp.maxGain = mode == 3 ? 1.05f : 0.85f;
    feedback.setParams (fp);

    SpectralSettings ss;
    ss.freeze = p.flag (EX_SPFREEZE); ss.smear = p[EX_SPSMEAR]; ss.shiftHz = p[EX_SPSHIFT]; ss.blur = p[EX_SPBLUR];
    ss.stretch = p[EX_SPSTRETCH]; ss.decay = p[EX_SPDECAY]; ss.resonance = p[EX_SPRES]; ss.random = p[EX_SPRAND];
    spectral.setSettings (ss);

    tapeStop.setRunning (! p.flag (EX_TAPESTOP), p[EX_STOPTIME]);
    outGain.setTargetValue (dbToGain (p[EX_OUTPUT]));
    mixAmt.setTargetValue (p[EX_MIX] * 0.01f);
    specMix.setTargetValue (p[EX_SPMIX]);

    // ---- processing
    for (int i = 0; i < n; ++i)
    {
        dryDelay[0].push (L[i]);
        dryDelay[1].push (R[i]);
        dryL[(size_t) i] = dryDelay[0].readInt (latency);
        dryR[(size_t) i] = dryDelay[1].readInt (latency);
    }

    degradation.process (L, R, n, ctx);
    if (! lowLatency) instability.process (L, R, n, ctx);

    if (modeXfade.isRamping() && previousMode != currentMode)
    {
        std::copy (L, L + n, prvL.begin());
        std::copy (R, R + n, prvR.begin());
        runCore (previousMode, prvL.data(), prvR.data(), n, ctx);
        runCore (currentMode, L, R, n, ctx);
        for (int i = 0; i < n; ++i)
        {
            const float t = modeXfade.next();
            L[i] = prvL[(size_t) i] + (L[i] - prvL[(size_t) i]) * t;
            R[i] = prvR[(size_t) i] + (R[i] - prvR[(size_t) i]) * t;
        }
    }
    else
    {
        // keep the granular buffer recording even in other modes so switching back is seamless
        if (currentMode != 0)
        {
            std::copy (L, L + n, tmpL.begin());
            std::copy (R, R + n, tmpR.begin());
            granular.process (tmpL.data(), tmpR.data(), n, ctx);
        }
        runCore (currentMode, L, R, n, ctx);
    }

    looper.process (L, R, n);      // always records, so a loop can be captured at any moment

    const bool specActive = specMix.getTargetValue() > 0.0005f || specMix.isSmoothing();
    if (specActive && ! spectralWasActive) spectral.reset();
    spectralWasActive = specActive;
    if (specActive)
    {
        std::copy (L, L + n, tmpL.begin());
        std::copy (R, R + n, tmpR.begin());
        spectral.process (tmpL.data(), tmpR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            const float m = specMix.getNextValue();
            L[i] += (tmpL[(size_t) i] - L[i]) * m;
            R[i] += (tmpR[(size_t) i] - R[i]) * m;
        }
    }

    feedback.process (L, R, n);
    if (! lowLatency) tapeStop.process (L, R, n, nullptr);

    float peak = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        const float m = mixAmt.getNextValue();
        const float wl = L[i] * g, wr = R[i] * g;
        peak = std::max (peak, std::max (std::abs (wl), std::abs (wr)));
        L[i] = sanitize (dryL[(size_t) i] + (wl - dryL[(size_t) i]) * m);
        R[i] = sanitize (dryR[(size_t) i] + (wr - dryR[(size_t) i]) * m);
    }
    if (shared != nullptr) shared->pushExpWavePeak (peak);
}

} // namespace tc
