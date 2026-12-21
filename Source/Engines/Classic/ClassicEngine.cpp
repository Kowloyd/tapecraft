#include "ClassicEngine.h"

namespace tc
{
using namespace dsp;

static constexpr float kTransportBaseMs = 3.0f;   // fixed latency of the transport-modulation path

void ClassicEngine::prepare (double sampleRate, int oversamplingIndex)
{
    fs = sampleRate;
    osIndex = juce::jlimit (0, 3, oversamplingIndex);
    osFactor = 1 << osIndex;

    if (osIndex > 0)
    {
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            2, (size_t) osIndex, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        oversampler->initProcessing ((size_t) kControlBlock);
    }
    else
    {
        oversampler.reset();
    }

    for (auto& h : hyst) h.setSampleRate (fs * osFactor);

    transport.prepare (fs, kTransportBaseMs, 4.2f);
    const int osLatency = oversampler ? (int) std::lround (oversampler->getLatencyInSamples()) : 0;
    latency = osLatency + transport.baseDelaySamples();

    for (auto& d : dryDelay) d.prepare (latency + 8);
    for (auto& d : printDelay) d.prepare ((int) (2.1 * fs));
    for (auto& d : dcOut) d.prepare (fs);

    wowRand.prepare (fs, 11u);     wowRand.setRate (0.35);
    driftRand.prepare (fs, 23u);   driftRand.setRate (0.12);
    flutterRand.prepare (fs, 37u); flutterRand.setRate (3.0);

    hissHp.setCutoff (fs, 180.0);
    for (auto& f : printHp) f.setCoefs (Biquad::HighPass, fs, 300.0, 0.707);
    for (auto& f : xtalkHp) f.setCoefs (Biquad::HighPass, fs, 600.0, 0.707);

    for (auto* s : { &recGain, &outGain, &mixAmt, &hissGain, &humGain, &xtalkGain, &printGain })
        s->reset (fs, 0.03);

    compAtt = (float) (1.0 - std::exp (-1.0 / (0.010 * fs)));
    compRel = (float) (1.0 - std::exp (-1.0 / (0.120 * fs)));
    reset();
}

void ClassicEngine::reset()
{
    for (auto& h : hyst) h.reset();
    for (auto* arr : { recShelf, recLow, playShelf, playLow, bump, bumpDip, gapLp, userLp, lfLoss, midColour, printHp, xtalkHp })
        for (int c = 0; c < 2; ++c) arr[c].reset();
    hissShape.reset();
    hissHp.reset();
    for (auto& d : dcOut) d.reset();
    for (auto& d : dryDelay) d.reset();
    for (auto& d : printDelay) d.reset();
    transport.reset();
    if (oversampler) oversampler->reset();
    compEnv = 0.f;
    dropoutLen = 0;
}

void ClassicEngine::updateParameters (const ParamValues& p) noexcept
{
    using namespace classic;
    const auto& mach = machine (p.choice (CL_MACHINE));
    const auto& form = formulation (p.choice (CL_TAPE));
    const int spIdx = p.choice (CL_SPEED);
    const auto& sp = speed (spIdx);
    const int eqStd = p.choice (CL_EQSTD);

    const float drive = p[CL_DRIVE];
    const float sat   = p[CL_SAT] * 0.1f;
    const float hystK = p[CL_HYST];
    const float bias  = p[CL_BIAS];
    const float age   = p[CL_AGE];

    // ---- record level / gain staging: drive, record level and alignment change colour, not loudness
    const float alignDb = alignmentOffsetDb (p.choice (CL_ALIGN));
    const float driveDb = drive * 0.9f;
    const float recDb = p[CL_RECORD] + alignDb + driveDb;
    recGain.setTargetValue (dbToGain (recDb));

    const float overBias = std::max (0.f, bias), underBias = std::max (0.f, -bias);
    // Automatic gain: the boost into the tape is undone at playback, minus the level the tape
    // itself absorbs when saturating (estimated from saturation depth), so hot settings stay near unity.
    const float satLossDb = juce::jlimit (0.f, 12.f, 0.55f * std::max (0.f, recDb) * (0.4f + 0.06f * p[CL_SAT]));
    outGain.setTargetValue (dbToGain (-recDb + satLossDb + p[CL_PLAYBACK] + p[CL_OUTPUT] - 0.3f * overBias));
    mixAmt.setTargetValue (p[CL_MIX] * 0.01f);

    // ---- tape compression
    const float headroom = p[CL_HEADROOM] + form.headroomDb;
    compThresholdDb = -10.f + headroom;
    compRatio = 1.f + p[CL_COMP] * 0.15f * form.compression * mach.compressionScale;

    // ---- magnetic model
    const double dN = 0.05 + 0.09 * drive;                                   // 0.05 .. 0.95
    const double Ms = form.Ms * mach.satScale * (1.6 - 1.1 * sat) * (1.0 - 0.03 * age);
    const double a = Ms / (0.01 + 6.0 * dN);
    const double width = juce::jlimit (0.05, 0.97, 0.05 + 0.09 * hystK + 0.02 * underBias * form.biasSensitivity);
    const double c = juce::jlimit (0.01, 0.99, std::sqrt (1.0 - width) - 0.01);
    const double k = form.k * mach.kScale * (1.0 + 0.06 * underBias * form.biasSensitivity);
    for (auto& h : hyst) h.setParams (Ms, a, 1.6e-3, k, c);

    // ---- record / playback equalisation (exact inverse shelves around the nonlinearity)
    const float corner = eqCornerHz (eqStd, spIdx);
    const float preDb = sp.preEmphDb + 0.4f * underBias;
    for (int ch = 0; ch < 2; ++ch)
    {
        recShelf[ch].setCoefs (Biquad::HighShelf, fs, corner, 0.707, preDb);
        playShelf[ch].setCoefs (Biquad::HighShelf, fs, corner, 0.707, -sp.preEmphDb);
        if (eqStd == 0) // NAB LF time constant (3180 us ~ 50 Hz)
        {
            recLow[ch].setCoefs (Biquad::LowShelf, fs, 50.0, 0.707, -6.0);
            playLow[ch].setCoefs (Biquad::LowShelf, fs, 50.0, 0.707, 6.0);
        }
        else
        {
            recLow[ch].setIdentity();
            playLow[ch].setIdentity();
        }

        const float bumpHz = sp.bumpHz * mach.bumpFreqMul;
        const float bumpDb = mach.bumpDb * (p[CL_LFBUMP] / 5.f);
        bump[ch].setCoefs (Biquad::Peak, fs, bumpHz, mach.bumpQ, bumpDb);
        bumpDip[ch].setCoefs (Biquad::Peak, fs, bumpHz * 2.3, 1.5, -0.4 * bumpDb);
        lfLoss[ch].setCoefs (Biquad::HighPass, fs, bumpHz * 0.35, 0.7);

        double gap = mach.gapHz15 * sp.gapMul * form.hfResponse * (1.0 - 0.05 * overBias) * (1.0 - 0.045 * age);
        gap = std::min (gap, fs * 0.45);
        gapLp[ch].setCoefs (Biquad::LowPass, fs, gap, 0.707);
        const double userHz = 20000.0 * std::pow (0.15, p[CL_HFROLL] / 10.0);
        userLp[ch].setCoefs (Biquad::LowPass, fs, std::min (userHz, fs * 0.45), 0.6);
        midColour[ch].setCoefs (Biquad::Peak, fs, 220.0, 0.8, mach.midColourDb * 0.6);
    }

    // ---- transport
    transport.setRunning (p.flag (CL_TRANSPORT), p[CL_STOPTIME]);
    const float speedNorm = sp.ips / 15.f;
    wowHz = 0.55f / std::sqrt (speedNorm);
    flutterHz = sp.flutterHz;
    // speed deviation (fraction) -> delay deviation amplitude (samples) = dev / (2 pi f) * fs
    const float wowDev = 0.0022f * (p[CL_WOW] / 10.f) * mach.wow / std::sqrt (speedNorm);
    const float flDev  = 0.0012f * (p[CL_FLUTTER] / 10.f) * mach.flutter;
    const float inDev  = 0.0015f * (p[CL_INSTAB] / 10.f) * mach.wow;
    wowDepth     = (float) (wowDev / (kTwoPi * wowHz) * fs);
    flutterDepth = (float) (flDev / (kTwoPi * flutterHz) * fs);
    instabDepth  = (float) (inDev / (kTwoPi * 0.15) * fs);

    // ---- noise, hum, crosstalk, print-through, dropouts
    const int tw = p.choice (CL_TAPEWIDTH), trk = p.choice (CL_TRACK);
    fullTrack = trk == 0;
    const float hissDb = mach.noiseDb + form.noiseDb + sp.noiseDb + tapeWidthNoiseDb (tw) + trackNoiseDb (trk) + 0.3f * age;
    const float nk = p[CL_NOISE] / 5.f;
    hissGain.setTargetValue (nk <= 0.f ? 0.f : dbToGain (hissDb) * std::pow (nk, 1.5f));
    hissShape.setCoefs (Biquad::LowPass, fs, std::min (14000.0 * sp.gapMul, fs * 0.45), 0.6);
    modNoiseAmt = 0.02f * nk * (1.f + 0.1f * age);

    const float hk = p[CL_HUM] / 5.f;
    humGain.setTargetValue (hk <= 0.f ? 0.f : dbToGain (-72.f) * hk * hk);
    humHz = p.choice (CL_HUMFREQ) == 0 ? 50.f : 60.f;

    const float xtDb = mach.crosstalkDb + trackCrosstalkDb (trk) + (p[CL_CROSSTALK] - 5.f) * 2.5f;
    xtalkGain.setTargetValue (fullTrack || p[CL_CROSSTALK] <= 0.f ? 0.f : dbToGain (xtDb));

    printDelaySamples = juce::jlimit (1, printDelay[0].maxDelay() - 1, (int) (sp.printDelaySec * fs));
    printGain.setTargetValue (p[CL_PRINT] <= 0.f ? 0.f : dbToGain (-58.f + p[CL_PRINT] * 2.8f));

    const float dropsPerSec = (p[CL_DROPOUTS] / 10.f) * 1.5f * form.dropoutProne + age * 0.03f * form.dropoutProne;
    dropoutProbPerSample = (float) (dropsPerSec / fs);

    transformerDrive = mach.transformerDrive * (1.f + 0.05f * drive);
    transformerAsym = mach.transformerAsym;
}

void ClassicEngine::process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
{
    updateParameters (ctx.P());

    // ---- latency-compensated dry
    for (int i = 0; i < n; ++i)
    {
        dryDelay[0].push (L[i]);
        dryDelay[1].push (R[i]);
        dryL[(size_t) i] = dryDelay[0].readInt (latency);
        dryR[(size_t) i] = dryDelay[1].readInt (latency);
    }

    // ---- input stage, compression, record EQ
    const float thrLin = dbToGain (compThresholdDb);
    for (int i = 0; i < n; ++i)
    {
        const float g = recGain.getNextValue();
        float l = L[i] * g, r = R[i] * g;
        const float lvl = std::max (std::abs (l), std::abs (r));
        compEnv += (lvl > compEnv ? compAtt : compRel) * (lvl - compEnv);
        float gr = 1.f;
        if (compEnv > thrLin * 0.5f && compRatio > 1.001f)
        {
            const float overDb = gainToDb (compEnv) - compThresholdDb;
            const float knee = 6.f;
            float redDb = 0.f;
            if (overDb > knee * 0.5f)       redDb = overDb * (1.f - 1.f / compRatio);
            else if (overDb > -knee * 0.5f) { const float x = overDb + knee * 0.5f; redDb = (1.f - 1.f / compRatio) * x * x / (2.f * knee); }
            gr = dbToGain (-redDb);
        }
        l *= gr; r *= gr;
        L[i] = recLow[0].process (recShelf[0].process (midColour[0].process (l)));
        R[i] = recLow[1].process (recShelf[1].process (midColour[1].process (r)));
    }

    // ---- magnetic tape (oversampled)
    if (oversampler)
    {
        float* chans[2] = { L, R };
        juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
        auto up = oversampler->processSamplesUp (block);
        for (size_t c = 0; c < 2; ++c)
        {
            float* d = up.getChannelPointer (c);
            for (size_t i = 0; i < up.getNumSamples(); ++i)
                d[i] = (float) hyst[c].process ((double) d[i]);
        }
        oversampler->processSamplesDown (block);
    }
    else
    {
        for (int i = 0; i < n; ++i)
        {
            L[i] = (float) hyst[0].process (L[i]);
            R[i] = (float) hyst[1].process (R[i]);
        }
    }

    // ---- playback head
    for (int i = 0; i < n; ++i)
    {
        float l = playShelf[0].process (playLow[0].process (L[i]));
        float r = playShelf[1].process (playLow[1].process (R[i]));
        l = lfLoss[0].process (userLp[0].process (gapLp[0].process (bumpDip[0].process (bump[0].process (l)))));
        r = lfLoss[1].process (userLp[1].process (gapLp[1].process (bumpDip[1].process (bump[1].process (r)))));
        L[i] = l; R[i] = r;
    }

    // ---- transport modulation (same tape for both channels)
    const double wInc = wowHz / fs, fInc = flutterHz / fs;
    for (int i = 0; i < n; ++i)
    {
        wowPhase += wInc;      if (wowPhase >= 1.0) wowPhase -= 1.0;
        flutterPhase += fInc;  if (flutterPhase >= 1.0) flutterPhase -= 1.0;
        const float w = (float) std::sin (kTwoPi * wowPhase) * 0.7f + wowRand.next() * 0.3f;
        const float f = (float) (std::sin (kTwoPi * flutterPhase) + 0.35 * std::sin (kTwoPi * 2.0 * flutterPhase + 0.7))
                        * (0.8f + 0.2f * flutterRand.next());
        modBuf[(size_t) i] = w * wowDepth + f * flutterDepth + driftRand.next() * instabDepth;
    }
    transport.process (L, R, n, modBuf.data());

    // ---- dropouts, print-through, noise, hum, crosstalk, transformer, output
    const double humInc = humHz / fs;
    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];

        if (dropoutLen == 0 && dropoutProbPerSample > 0.f && rng.uni() < dropoutProbPerSample)
        {
            dropoutLen = (int) ((0.005 + 0.055 * rng.uni()) * fs);
            dropoutPos = 0;
            dropoutDepth = 0.15f + 0.6f * rng.uni();
        }
        if (dropoutLen > 0)
        {
            const float t = (float) dropoutPos / (float) dropoutLen;
            const float s = std::sin ((float) kPi * t);
            const float g = 1.f - dropoutDepth * s * s;
            l *= g; r *= g;
            if (++dropoutPos >= dropoutLen) dropoutLen = 0;
        }

        printDelay[0].push (l);
        printDelay[1].push (r);
        const float pg = printGain.getNextValue();
        if (pg > 0.f)
        {
            l += printHp[0].process (printDelay[0].readInt (printDelaySamples)) * pg;
            r += printHp[1].process (printDelay[1].readInt (printDelaySamples)) * pg;
        }

        const float hg = hissGain.getNextValue();
        if (hg > 0.f)
        {
            const float env = 0.5f * (std::abs (l) + std::abs (r));
            const float nl = hissShape.process (hissHp.process (rng.bip()));
            const float nr = rng.bip() * 0.5f + nl * 0.5f;    // partially correlated (same tape, different tracks)
            l += nl * hg * (1.f + modNoiseAmt * 40.f * env);
            r += nr * hg * (1.f + modNoiseAmt * 40.f * env);
        }

        const float hum = humGain.getNextValue();
        if (hum > 0.f)
        {
            humPhase += humInc; if (humPhase >= 1.0) humPhase -= 1.0;
            const float hv = (float) (std::sin (kTwoPi * humPhase) + 0.5 * std::sin (kTwoPi * 2 * humPhase) + 0.3 * std::sin (kTwoPi * 3 * humPhase));
            l += hv * hum; r += hv * hum;
        }

        const float xt = xtalkGain.getNextValue();
        if (xt > 0.f)
        {
            const float xl = xtalkHp[0].process (r) * xt;
            const float xr = xtalkHp[1].process (l) * xt;
            l += xl; r += xr;
        }
        if (fullTrack) { const float m = 0.5f * (l + r); l = r = m; }

        // output transformer: soft saturation with even-harmonic asymmetry
        const float td = transformerDrive;
        l = dcOut[0].process ((fastTanh ((l + transformerAsym * 0.15f * l * l) * (1.f + td)) ) / (1.f + td));
        r = dcOut[1].process ((fastTanh ((r + transformerAsym * 0.15f * r * r) * (1.f + td)) ) / (1.f + td));

        const float og = outGain.getNextValue();
        const float mix = mixAmt.getNextValue();
        L[i] = sanitize (dryL[(size_t) i] + (l * og - dryL[(size_t) i]) * mix);
        R[i] = sanitize (dryR[(size_t) i] + (r * og - dryR[(size_t) i]) * mix);
    }
}

} // namespace tc
