#include "GranularProcessor.h"

namespace tc::exp
{
using namespace dsp;

void GranularProcessor::prepare (double sr)
{
    fs = sr;
    size = 1;
    while (size < (int) (kBufferSeconds * sr)) size <<= 1;
    mask = size - 1;
    bufL.assign ((size_t) size, 0.f);
    bufR.assign ((size_t) size, 0.f);
    outGain.prepare (sr, 0.05);
    outGain.setImmediate (1.f);
    reset();
}

void GranularProcessor::reset()
{
    std::fill (bufL.begin(), bufL.end(), 0.f);
    std::fill (bufR.begin(), bufR.end(), 0.f);
    for (auto& g : grains) g.active = false;
    writePos = 0;
    countdown = 0.0;
    fbL = fbR = 0.f;
    lastSyncStep = -1;
}

float GranularProcessor::readBuf (const std::vector<float>& b, double pos) const noexcept
{
    const double fl = std::floor (pos);
    const int i = (int) fl;
    const float t = (float) (pos - fl);
    return hermite (b[(size_t) ((i - 1) & mask)], b[(size_t) (i & mask)], b[(size_t) ((i + 1) & mask)], b[(size_t) ((i + 2) & mask)], t);
}

float GranularProcessor::envelope (float t) const noexcept
{
    float e;
    switch (prm.envelope)
    {
        case 1: // Tukey: flat centre, taper = crossfade
        {
            const float taper = clampf (prm.xfade, 0.02f, 1.f) * 0.5f;
            if (t < taper)            e = 0.5f - 0.5f * std::cos ((float) kPi * t / taper);
            else if (t > 1.f - taper) e = 0.5f - 0.5f * std::cos ((float) kPi * (1.f - t) / taper);
            else                      e = 1.f;
            break;
        }
        case 2: e = 1.f - std::abs (2.f * t - 1.f); break;                    // Triangle
        case 3: // Expo decay with short attack
        {
            const float att = 0.02f + 0.1f * prm.xfade;
            e = t < att ? t / att : std::exp (-5.f * (t - att) / (1.f - att));
            if (t > 0.97f) e *= (1.f - t) / 0.03f;
            break;
        }
        default: e = 0.5f - 0.5f * std::cos ((float) kTwoPi * t); break;     // Hann
    }
    // Texture hardens the envelope (sharper, more percussive grains)
    const float ex = 1.f - 0.75f * clampf (prm.texture, 0.f, 1.f);
    return std::pow (std::max (0.f, e), ex);
}

void GranularProcessor::spawn() noexcept
{
    Grain* g = nullptr;
    for (auto& gr : grains) if (! gr.active) { g = &gr; break; }
    if (g == nullptr) return;

    const float rnd = prm.random;
    const float sizeMs = clampf (prm.sizeMs * (1.f + rnd * 0.5f * rng.bip()), 5.f, 1500.f);
    const int length = std::max (16, (int) (sizeMs * 0.001f * fs));

    const float semis = prm.pitchSemis + prm.pitchRandom * 12.f * rng.bip();
    const double ratio = std::pow (2.0, semis / 12.0);
    const bool rev = prm.reverse || (rng.uni() < rnd * 0.25f);

    // distance back from the write head
    const double maxBack = (double) size - (double) length * ratio - 64.0;
    double back = prm.position * 4.0 * fs + prm.scatter * rng.uni() * 1.0 * fs;
    if (! rev)
    {
        // forward grains with ratio > 1 travel toward the write head: keep a safe margin
        const double need = (double) length * std::max (0.0, ratio - 1.0) + 64.0;
        back = std::max (back, need);
    }
    else
    {
        back = std::max (back, 64.0);
    }
    back = std::min (back, std::max (64.0, maxBack));

    g->active = true;
    g->length = length;
    g->age = 0;
    g->pos = (double) writePos - back;
    g->inc = rev ? -ratio : ratio;
    float pl, pr;
    panGains (prm.spread * rng.bip(), pl, pr);
    g->gl = pl; g->gr = pr;
}

void GranularProcessor::process (float* L, float* R, int n, const ProcessContext& ctx) noexcept
{
    const float grainsPerSec = 1.f + prm.density * prm.density * 79.f;
    const float overlap = std::max (1.f, grainsPerSec * prm.sizeMs * 0.001f);
    // overlapping uncorrelated grains add in power; Hann mean-square = 0.375
    const float norm = 1.f / std::sqrt (std::max (1.f, 0.375f * overlap));
    const float freeze = clampf (prm.freeze, 0.f, 1.f);
    const float fb = clampf (prm.feedback, 0.f, 0.95f);

    double interval;
    if (prm.sync)
        interval = ctx.divisionSamples (prm.division) / (1.0 + prm.density * 7.0);
    else
        interval = fs / grainsPerSec;

    for (int i = 0; i < n; ++i)
    {
        // write (freeze = keep old content; feedback = grains re-recorded)
        const float inL = L[i] + fbL * fb, inR = R[i] + fbR * fb;
        float& wl = bufL[(size_t) writePos];
        float& wr = bufR[(size_t) writePos];
        wl = wl * freeze + fastTanh (inL) * (1.f - freeze);
        wr = wr * freeze + fastTanh (inR) * (1.f - freeze);
        writePos = (writePos + 1) & mask;

        // scheduler
        bool trig = false;
        if (prm.sync && ctx.isPlaying && ctx.ppqValid)
        {
            const double samplePos = ctx.ppq * ctx.samplesPerBeat() + i;
            const long step = (long) std::floor (samplePos / interval);
            if (step != lastSyncStep) { lastSyncStep = step; trig = rng.uni() > prm.random * 0.5f; }
        }
        else
        {
            countdown -= 1.0;
            if (countdown <= 0.0)
            {
                trig = true;
                countdown += interval * (1.0 + prm.random * 0.9 * rng.bip());
                if (countdown < 1.0) countdown = 1.0;
            }
        }
        if (trig) spawn();

        float ol = 0.f, orr = 0.f;
        for (auto& g : grains)
        {
            if (! g.active) continue;
            const float t = (float) g.age / (float) g.length;
            const float e = envelope (t);
            ol += readBuf (bufL, g.pos) * e * g.gl;
            orr += readBuf (bufR, g.pos) * e * g.gr;
            g.pos += g.inc;
            if (++g.age >= g.length) g.active = false;
        }
        ol *= norm; orr *= norm;
        fbL = ol; fbR = orr;
        L[i] = ol;
        R[i] = orr;
    }
}

} // namespace tc::exp
