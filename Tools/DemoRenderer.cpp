// TapecraftDemo — offline tool: renders demo audio through the real plugin processor and
// captures screenshots of the real editor (no host needed).
//   TapecraftDemo <outputDir>
#include "Core/PluginProcessor.h"
#include "GUI/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

using namespace juce;

namespace
{
constexpr double kSR = 48000.0;
constexpr double kBpm = 100.0;

double midiHz (int n) { return 440.0 * std::pow (2.0, (n - 69) / 12.0); }

// ---- simple synthesized source material (original) ------------------------------------
AudioBuffer<float> makeBand (double seconds)
{
    const int N = (int) (seconds * kSR);
    AudioBuffer<float> b (2, N);
    b.clear();
    Random rnd (5);
    const double beat = 60.0 / kBpm;
    const int chords[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 52, 55 }, { 55, 59, 62 } };   // Am F C G
    const int bassN[4] = { 45, 41, 36, 43 };

    auto add = [&] (int ch, int i, float v) { if (i >= 0 && i < N) b.addSample (ch, i, v); };

    for (int bar = 0; bar * 4 * beat < seconds; ++bar)
    {
        const double t0 = bar * 4 * beat;
        const int c = bar % 4;
        for (int step = 0; step < 16; ++step)
        {
            const double ts = t0 + step * beat / 4.0;
            const int s0 = (int) (ts * kSR);
            // kick
            if (step % 4 == 0 || step == 10)
                for (int i = 0; i < (int) (0.35 * kSR); ++i)
                {
                    const double t = i / kSR;
                    const double f = 45.0 + 90.0 * std::exp (-t * 30.0);
                    static double ph = 0; ph += f / kSR;
                    const float v = (float) (std::sin (2 * MathConstants<double>::pi * ph) * std::exp (-t * 9.0) * 0.8);
                    add (0, s0 + i, v); add (1, s0 + i, v);
                }
            // snare
            if (step == 4 || step == 12)
                for (int i = 0; i < (int) (0.22 * kSR); ++i)
                {
                    const double t = i / kSR;
                    const float v = (float) ((rnd.nextFloat() * 2 - 1) * std::exp (-t * 18.0) * 0.35
                                             + std::sin (2 * MathConstants<double>::pi * 190.0 * t) * std::exp (-t * 30.0) * 0.3);
                    add (0, s0 + i, v * 0.9f); add (1, s0 + i, v);
                }
            // hats
            {
                float hp = 0, last = 0;
                for (int i = 0; i < (int) (0.04 * kSR); ++i)
                {
                    const double t = i / kSR;
                    const float n = rnd.nextFloat() * 2 - 1;
                    hp = n - last; last = n;
                    const float v = hp * (float) std::exp (-t * 90.0) * (step % 2 ? 0.08f : 0.14f);
                    add (0, s0 + i, v * 0.7f); add (1, s0 + i, v);
                }
            }
            // bass (8th notes, filtered saw)
            if (step % 2 == 0)
            {
                const double f = midiHz (bassN[c] - 12 + (step == 14 ? 12 : 0));
                float lp = 0;
                for (int i = 0; i < (int) (beat / 2 * kSR * 0.9); ++i)
                {
                    const double t = i / kSR;
                    const double saw = 2.0 * std::fmod (f * t, 1.0) - 1.0;
                    lp += 0.08f * ((float) saw - lp);
                    const float v = lp * (float) (std::exp (-t * 3.0) * 0.45);
                    add (0, s0 + i, v); add (1, s0 + i, v);
                }
            }
            // e-piano stabs on beats 1 and the "and" of 2
            if (step == 0 || step == 6 || step == 8)
                for (int k = 0; k < 3; ++k)
                {
                    const double f = midiHz (chords[c][k]);
                    for (int i = 0; i < (int) (beat * 1.5 * kSR); ++i)
                    {
                        const double t = i / kSR;
                        const double env = std::exp (-t * 2.8) * std::min (1.0, t * 400.0);
                        const float v = (float) ((std::sin (2 * MathConstants<double>::pi * f * t)
                                                  + 0.3 * std::sin (2 * MathConstants<double>::pi * 2 * f * t) * std::exp (-t * 6.0)) * env * 0.11);
                        add (0, s0 + i, v * (k == 0 ? 1.f : 0.7f)); add (1, s0 + i, v * (k == 2 ? 1.f : 0.7f));
                    }
                }
        }
    }
    b.applyGain (0.5f / juce::jmax (0.001f, b.getMagnitude (0, b.getNumSamples())));   // peak -6 dBFS
    return b;
}

AudioBuffer<float> makeKeys (double seconds)
{
    const int N = (int) (seconds * kSR);
    AudioBuffer<float> b (2, N);
    b.clear();
    const int melody[] = { 69, 72, 76, 74, 72, 69, 67, 64, 65, 69, 72, 71, 67, 64, 62, 64 };
    const double noteLen = 0.6;
    for (int n = 0; n * noteLen < seconds - 2.0; ++n)
    {
        const double f = midiHz (melody[n % 16]);
        const int s0 = (int) (n * noteLen * kSR);
        const float pan = (n % 3 - 1) * 0.4f;
        for (int i = 0; i < (int) (2.5 * kSR) && s0 + i < N; ++i)
        {
            const double t = i / kSR;
            const double env = std::exp (-t * 1.6) * std::min (1.0, t * 300.0);
            double v = 0;
            for (int h = 1; h <= 5; ++h) v += std::sin (2 * MathConstants<double>::pi * f * h * t * (1.0 + 0.0004 * h)) * std::exp (-t * h * 0.9) / (h * h);
            b.addSample (0, s0 + i, (float) (v * env * 0.22 * (1.0 - pan)));
            b.addSample (1, s0 + i, (float) (v * env * 0.22 * (1.0 + pan)));
        }
    }
    // soft low pad (A minor) under the melody
    for (int i = 0; i < N; ++i)
    {
        const double t = i / kSR;
        const double env = std::min (1.0, t / 2.0) * std::min (1.0, (seconds - t) / 2.0);
        double v = 0;
        for (int note : { 45, 52, 57, 60 }) v += std::sin (2 * MathConstants<double>::pi * midiHz (note) * t + note);
        b.addSample (0, i, (float) (v * env * 0.025));
        b.addSample (1, i, (float) (v * env * 0.025 * 0.9));
    }
    return b;
}

void writeWav (const File& f, const AudioBuffer<float>& b)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<OutputStream> os (f.createOutputStream().release());
    if (auto* w = wav.createWriterFor (os.get(), kSR, 2, 24, {}, 0))
    {
        os.release();
        std::unique_ptr<AudioFormatWriter> writer (w);
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
}

bool loadPreset (tc::TapecraftProcessor& p, const String& name)
{
    auto& pm = p.getPresets();
    for (int i = 0; i < pm.entries().size(); ++i)
        if (pm.entries().getReference (i).name == name) return pm.loadIndex (i);
    return false;
}

AudioBuffer<float> render (tc::TapecraftProcessor& p, const AudioBuffer<float>& src, double tailSec)
{
    const int lat = p.getLatencySamples();
    const int total = src.getNumSamples() + (int) (tailSec * kSR) + lat;
    AudioBuffer<float> out (2, total);
    MidiBuffer midi;
    const int bs = 512;
    AudioBuffer<float> block (2, bs);
    // warm-up silence so smoothed parameters settle
    for (int i = 0; i < 40; ++i) { block.clear(); p.processBlock (block, midi); }
    for (int pos = 0; pos < total; pos += bs)
    {
        const int n = jmin (bs, total - pos);
        block.setSize (2, n, false, false, true);
        block.clear();
        for (int c = 0; c < 2; ++c)
            if (pos < src.getNumSamples())
                block.copyFrom (c, 0, src, c, pos, jmin (n, src.getNumSamples() - pos));
        p.processBlock (block, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, block, c, 0, n);
        block.setSize (2, bs, false, false, true);
    }
    // remove latency so the file starts on time
    AudioBuffer<float> trimmed (2, total - lat);
    for (int c = 0; c < 2; ++c) trimmed.copyFrom (c, 0, out, c, lat, total - lat);
    return trimmed;
}

void snapshot (Component& c, const File& f, float scale = 1.f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat png;
    png.writeImageToStream (img, os);
}
} // namespace

int main (int argc, char* argv[])
{
    ScopedJuceInitialiser_GUI init;
    const File outDir (argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getCurrentWorkingDirectory());
    outDir.createDirectory();

    const auto band = makeBand (14.4);   // 6 bars at 100 BPM
    const auto keys = makeKeys (14.0);
    writeWav (outDir.getChildFile ("00_source_band_dry.wav"), band);
    writeWav (outDir.getChildFile ("00_source_keys_dry.wav"), keys);

    struct Job { const char* file; const char* preset; bool useKeys; double tail; };
    const Job jobs[] = {
        { "01_Classic_Warm_456_Bus.wav",       "Warm 456 Bus",         false, 1.0 },
        { "02_Classic_A80_Drum_Smash.wav",     "A80 Drum Smash",       false, 1.0 },
        { "03_Classic_Revox_Home_Demo.wav",    "Revox Home Demo",      false, 2.5 },
        { "04_Experimental_Grain_Cloud.wav",   "Grain Cloud",          false, 3.0 },
        { "05_Experimental_Stutter.wav",       "Stutter Machine",      false, 1.0 },
        { "06_Experimental_Rotten_Cassette.wav","Rotten Cassette",     false, 1.0 },
        { "07_Cinema_Cinematic_Tape_Space.wav","Cinematic Tape Space", true,  6.0 },
        { "08_Cinema_Infinite_Drone.wav",      "Infinite Drone",       true,  6.0 },
        { "09_Cinema_Frozen_Spectrum.wav",     "Frozen Spectrum",      true,  5.0 },
        { "10_Hybrid_Three_Machines.wav",      "Three Machines",       false, 4.0 },
    };

    for (const auto& j : jobs)
    {
        tc::TapecraftProcessor p;
        p.setPlayConfigDetails (2, 2, kSR, 512);
        p.prepareToPlay (kSR, 512);
        if (! loadPreset (p, j.preset)) { std::printf ("preset not found: %s\n", j.preset); continue; }
        MessageManager::getInstance()->runDispatchLoopUntil (20);
        auto out = render (p, j.useKeys ? keys : band, j.tail);
        const float peak = out.getMagnitude (0, out.getNumSamples());
        if (peak > 0.98f) out.applyGain (0.98f / peak);
        writeWav (outDir.getChildFile (j.file), out);
        std::printf ("rendered %-38s peak %.2f dBFS  latency %d samples\n", j.file, Decibels::gainToDecibels (peak), p.getLatencySamples());
    }

    // ---- GUI screenshots (real editor, after feeding audio so meters & displays are alive)
    {
        tc::TapecraftProcessor p;
        p.setPlayConfigDetails (2, 2, kSR, 512);
        p.prepareToPlay (kSR, 512);
        loadPreset (p, "Three Machines");
        p.param (tc::CI_ON)->setValueNotifyingHost (1.f);
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (1500, 1000);
        MidiBuffer midi;
        AudioBuffer<float> block (2, 512);
        for (int pos = 0; pos + 512 < band.getNumSamples() / 2; pos += 512)
        {
            for (int c = 0; c < 2; ++c) block.copyFrom (c, 0, band, c, pos, 512);
            p.processBlock (block, midi);
            if ((pos / 512) % 4 == 0) MessageManager::getInstance()->runDispatchLoopUntil (8);
        }
        MessageManager::getInstance()->runDispatchLoopUntil (300);
        snapshot (*ed, outDir.getChildFile ("gui_main_100.png"));

        tc::MainPanel* mp = nullptr;
        for (auto* child : ed->getChildren())
            if (auto* m = dynamic_cast<tc::MainPanel*> (child)) mp = m;
        if (mp != nullptr)
            {
                mp->showAdvanced (1);
                MessageManager::getInstance()->runDispatchLoopUntil (200);
                snapshot (*ed, outDir.getChildFile ("gui_advanced_experimental.png"));
                mp->showAdvanced (11);
                MessageManager::getInstance()->runDispatchLoopUntil (200);
                snapshot (*ed, outDir.getChildFile ("gui_advanced_modmatrix.png"));
                mp->hideOverlays();
            }
        ed.reset();
    }
    std::printf ("done -> %s\n", outDir.getFullPathName().toRawUTF8());
    return 0;
}
