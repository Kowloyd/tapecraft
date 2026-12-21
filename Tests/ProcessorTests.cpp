// Unit / integration tests. These have NOT been executed yet (awaiting build authorisation).
#include "Core/PluginProcessor.h"
#include "DSP/DspCore.h"
#include "Engines/Experimental/GranularProcessor.h"
#include "Engines/Experimental/MagneticFeedback.h"
#include "MasterEffects/Limiter.h"

namespace tc::test
{
using namespace juce;

static void setParam (TapecraftProcessor& p, int index, float plain)
{
    auto* prm = p.param (index);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

static bool allFinite (const AudioBuffer<float>& b, float limit = 64.f)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (c, i);
            if (! std::isfinite (v) || std::abs (v) > limit) return false;
        }
    return true;
}

static void fillNoise (AudioBuffer<float>& b, Random& r, float gain = 0.3f)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (c, i, (r.nextFloat() * 2.f - 1.f) * gain);
}

static void run (TapecraftProcessor& p, int blocks, int blockSize, Random& r, bool* ok = nullptr)
{
    AudioBuffer<float> buf (2, blockSize);
    MidiBuffer midi;
    for (int b = 0; b < blocks; ++b)
    {
        fillNoise (buf, r);
        p.processBlock (buf, midi);
        if (ok != nullptr && ! allFinite (buf)) *ok = false;
    }
}

// ------------------------------------------------------------------------------------------
class ParameterTests : public UnitTest
{
public:
    ParameterTests() : UnitTest ("Parameter validation", "TAPECRAFT") {}
    void runTest() override
    {
        beginTest ("unique IDs, valid ranges and defaults");
        StringArray ids;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& d = paramDef (i);
            expect (d.index == i, String ("index mismatch: ") + d.id);
            expect (! ids.contains (d.id), String ("duplicate id: ") + d.id);
            ids.add (d.id);
            if (d.type == ParamDef::Float || d.type == ParamDef::Int)
            {
                expect (d.minValue < d.maxValue, String ("range: ") + d.id);
                expect (d.defaultValue >= d.minValue && d.defaultValue <= d.maxValue, String ("default: ") + d.id);
            }
            if (d.type == ParamDef::Choice)
                expect ((int) d.defaultValue < choiceList (i).size(), String ("choice default: ") + d.id);
            expect (findParamIndex (d.id) == i);
        }

        beginTest ("mod destinations are valid continuous parameters");
        for (int dst : modDestinations())
            if (dst >= 0) expect (paramDef (dst).type == ParamDef::Float || paramDef (dst).type == ParamDef::Int);

        beginTest ("APVTS exposes every parameter");
        TapecraftProcessor p;
        for (int i = 0; i < kNumParams; ++i) expect (p.param (i) != nullptr, paramDef (i).id);
    }
};

// ------------------------------------------------------------------------------------------
class EngineCombinationTests : public UnitTest
{
public:
    EngineCombinationTests() : UnitTest ("Engine combinations & routing", "TAPECRAFT") {}
    void runTest() override
    {
        Random r (42);
        TapecraftProcessor p;
        p.prepareToPlay (48000.0, 512);

        for (int routing = 0; routing < 3; ++routing)
        {
            setParam (p, ROUTING_MODE, (float) routing);
            for (int sub = 0; sub < 6; ++sub)
            {
                setParam (p, SERIAL_ORDER, (float) sub);
                setParam (p, HYBRID_TOPO, (float) sub);
                for (int mask = 0; mask < 8; ++mask)
                {
                    beginTest ("routing " + String (routing) + " / variant " + String (sub) + " / engines " + String (mask));
                    setParam (p, CL_ON, (mask & 1) ? 1.f : 0.f);
                    setParam (p, EX_ON, (mask & 2) ? 1.f : 0.f);
                    setParam (p, CI_ON, (mask & 4) ? 1.f : 0.f);
                    bool ok = true;
                    run (p, 12, 512, r, &ok);
                    expect (ok, "non-finite or exploding output");
                }
                if (routing == 0) break;   // parallel has no sub-variants
            }
        }
    }
};

// ------------------------------------------------------------------------------------------
class LatencyTests : public UnitTest
{
public:
    LatencyTests() : UnitTest ("Latency reporting", "TAPECRAFT") {}
    void runTest() override
    {
        for (int os = 0; os < 4; ++os)
        {
            beginTest ("impulse arrives at the reported latency, OS index " + String (os));
            TapecraftProcessor p;
            setParam (p, OVERSAMPLING, (float) os);
            p.prepareToPlay (48000.0, 256);
            // transparent configuration: classic only, fully dry; master inserts off
            setParam (p, CL_MIX, 0.f); setParam (p, EX_ON, 0.f); setParam (p, CI_ON, 0.f);
            setParam (p, SAT_ON, 0.f); setParam (p, EQ_ON, 0.f); setParam (p, LIMITER_ON, 0.f);
            for (int id : { REV_ON, DLY_ON, MOD_ON, SPC_ON }) setParam (p, id, 0.f);
            setParam (p, MIX_UNITY, 0.f);

            MidiBuffer midi;
            AudioBuffer<float> buf (2, 256);
            for (int i = 0; i < 40; ++i) { buf.clear(); p.processBlock (buf, midi); }   // let ramps settle

            const int lat = p.getLatencySamples();
            const int total = lat + 1024;
            std::vector<float> out;
            for (int pos = 0; pos < total; pos += 256)
            {
                buf.clear();
                if (pos == 0) { buf.setSample (0, 0, 1.f); buf.setSample (1, 0, 1.f); }
                p.processBlock (buf, midi);
                for (int i = 0; i < 256; ++i) out.push_back (buf.getSample (0, i));
            }
            int peakIdx = 0;
            for (int i = 1; i < (int) out.size(); ++i) if (std::abs (out[(size_t) i]) > std::abs (out[(size_t) peakIdx])) peakIdx = i;
            expectWithinAbsoluteError (peakIdx, lat, 2);
        }
    }
};

// ------------------------------------------------------------------------------------------
class SafetyTests : public UnitTest
{
public:
    SafetyTests() : UnitTest ("Feedback & buffer safety", "TAPECRAFT") {}
    void runTest() override
    {
        Random r (7);

        beginTest ("magnetic feedback at maximum gain stays bounded");
        {
            exp::MagneticFeedback fb;
            fb.prepare (48000.0);
            exp::FeedbackParams prm; prm.amount = 1.f; prm.maxGain = 1.05f; prm.saturation = 1.f; prm.diffusion = 1.f;
            fb.setParams (prm);
            float L[64], R[64];
            float peak = 0.f;
            for (int b = 0; b < 48000 * 20 / 64; ++b)
            {
                for (int i = 0; i < 64; ++i) { L[i] = (r.nextFloat() * 2.f - 1.f) * 0.9f; R[i] = L[i]; }
                fb.process (L, R, 64);
                for (int i = 0; i < 64; ++i) peak = jmax (peak, std::abs (L[i]));
            }
            expect (std::isfinite (peak) && peak < 8.f, "feedback peak " + String (peak));
        }

        beginTest ("granular processor survives extreme parameters");
        {
            exp::GranularProcessor g;
            g.prepare (96000.0);
            exp::GranularParams prm;
            prm.sizeMs = 1000.f; prm.density = 1.f; prm.pitchSemis = 12.f; prm.pitchRandom = 1.f;
            prm.scatter = 1.f; prm.position = 1.f; prm.feedback = 0.95f; prm.random = 1.f; prm.freeze = 0.5f;
            g.setParams (prm);
            ParamValues pv; ProcessContext ctx; ctx.p = &pv; ctx.sampleRate = 96000.0;
            float L[64], R[64];
            bool ok = true;
            for (int b = 0; b < 96000 * 10 / 64; ++b)
            {
                for (int i = 0; i < 64; ++i) { L[i] = r.nextFloat() - 0.5f; R[i] = -L[i]; }
                g.process (L, R, 64, ctx);
                for (int i = 0; i < 64; ++i) ok &= std::isfinite (L[i]) && std::abs (L[i]) < 32.f;
            }
            expect (ok);
        }

        beginTest ("limiter never exceeds the ceiling");
        {
            Limiter lim;
            lim.prepare (44100.0);
            lim.setParams (true, -1.f, 50.f);
            const float ceil = Decibels::decibelsToGain (-1.f);
            float L[64], R[64];
            float peak = 0.f;
            for (int b = 0; b < 2000; ++b)
            {
                for (int i = 0; i < 64; ++i) { L[i] = (r.nextFloat() * 2.f - 1.f) * 4.f; R[i] = L[i] * 0.5f; }
                lim.process (L, R, 64);
                if (b > 2) for (int i = 0; i < 64; ++i) peak = jmax (peak, std::abs (L[i]), std::abs (R[i]));
            }
            expect (peak <= ceil + 1.0e-4f, "limiter peak " + String (peak));
        }

        beginTest ("all modes, all oversampling factors, extreme settings");
        {
            TapecraftProcessor p;
            p.prepareToPlay (44100.0, 333);
            for (int id : { EX_FEEDBACK, EX_GFB, DLY_FB, CI_SUSFB, CI_L1_FB, CI_L2_FB }) setParam (p, id, 1e9f);  // clamps to max
            setParam (p, CI_FREEZE, 1.f);
            setParam (p, CL_DRIVE, 10.f);
            setParam (p, SAT_DRIVE, 24.f);
            bool ok = true;
            for (int m = 0; m < 4; ++m)
            {
                setParam (p, EX_MODE, (float) m);
                setParam (p, CI_MODE, (float) m);
                setParam (p, REV_MODE, (float) (m + 3));
                run (p, 60, 333, r, &ok);
            }
            expect (ok);
        }
    }
};

// ------------------------------------------------------------------------------------------
class StateTests : public UnitTest
{
public:
    StateTests() : UnitTest ("State, presets, sample rate & block size", "TAPECRAFT") {}
    void runTest() override
    {
        Random r (99);

        beginTest ("state round-trip");
        {
            TapecraftProcessor a, b;
            setParam (a, CL_DRIVE, 7.25f);
            setParam (a, EX_MODE, 2.f);
            setParam (a, ROUTING_MODE, 2.f);
            a.getMidiLearn().startLearning (CI_SIZE);
            MemoryBlock mb;
            a.getStateInformation (mb);
            b.setStateInformation (mb.getData(), (int) mb.getSize());
            expectWithinAbsoluteError (b.getBridge().raw (CL_DRIVE), 7.25f, 0.01f);
            expectEquals ((int) b.getBridge().raw (EX_MODE), 2);
            expectEquals ((int) b.getBridge().raw (ROUTING_MODE), 2);
        }

        beginTest ("every factory preset loads and processes safely");
        {
            TapecraftProcessor p;
            p.prepareToPlay (48000.0, 256);
            auto& pm = p.getPresets();
            for (int i = 0; i < pm.entries().size(); ++i)
            {
                if (! pm.entries().getReference (i).factory) continue;
                expect (pm.loadIndex (i), pm.entries().getReference (i).name);
                bool ok = true;
                run (p, 20, 256, r, &ok);
                expect (ok, pm.entries().getReference (i).name);
            }
        }

        beginTest ("sample-rate and block-size changes");
        {
            TapecraftProcessor p;
            for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
                for (int bs : { 1, 17, 64, 480, 1024, 4096 })
                {
                    p.prepareToPlay (sr, bs);
                    bool ok = true;
                    run (p, 4, bs, r, &ok);
                    expect (ok, String (sr) + " Hz / " + String (bs));
                }
        }

        beginTest ("mono layout");
        {
            TapecraftProcessor p;
            AudioProcessor::BusesLayout layout;
            layout.inputBuses.add (AudioChannelSet::mono());
            layout.outputBuses.add (AudioChannelSet::mono());
            expect (p.setBusesLayout (layout));
            p.prepareToPlay (48000.0, 128);
            AudioBuffer<float> buf (1, 128);
            MidiBuffer midi;
            bool ok = true;
            for (int i = 0; i < 50; ++i) { fillNoise (buf, r); p.processBlock (buf, midi); ok &= allFinite (buf); }
            expect (ok);
        }
    }
};

static ParameterTests parameterTests;
static EngineCombinationTests engineCombinationTests;
static LatencyTests latencyTests;
static SafetyTests safetyTests;
static StateTests stateTests;

} // namespace tc::test
