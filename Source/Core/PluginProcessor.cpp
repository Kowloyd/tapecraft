#include "PluginProcessor.h"
#include "../GUI/PluginEditor.h"

namespace tc
{

TapecraftProcessor::TapecraftProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TAPECRAFT_STATE", createParameterLayout())
{
    bridge.attach (apvts);
    midiLearn = std::make_unique<MidiLearn> (bridge);
    session = std::make_unique<SessionTools> (apvts, bridge);
    presets = std::make_unique<PresetManager> (apvts,
        [this] (juce::ValueTree& t) { saveExtra (t); },
        [this] (const juce::ValueTree& t) { loadExtra (t); });

    // MIDI Program Change n loads preset n of the preset list (factory presets first, then user presets)
    midiLearn->onProgramChange = [this] (int program)
    {
        if (program < presets->entries().size()) presets->loadIndex (program);
    };

    experimental.setSharedState (&shared);
    cinema.setSharedState (&shared);
    router.setEngines (&classic, &experimental, &cinema);
    router.setSharedState (&shared);
    master.setSharedState (&shared);

    apvts.addParameterListener ("oversampling", this);
    apvts.addParameterListener ("low_latency", this);
}

TapecraftProcessor::~TapecraftProcessor()
{
    cancelPendingUpdate();
    midiLearn->onProgramChange = nullptr;
    apvts.removeParameterListener ("oversampling", this);
    apvts.removeParameterListener ("low_latency", this);
}

bool TapecraftProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    const bool outOk = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    const bool inOk = in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
    return outOk && inOk && in.size() <= out.size();
}

void TapecraftProcessor::prepareToPlay (double sampleRate, int)
{
    prepareInternal (sampleRate);
}

void TapecraftProcessor::prepareInternal (double sampleRate)
{
    currentSampleRate = sampleRate;
    configuredOversampling = (int) std::lround (bridge.raw (OVERSAMPLING));
    configuredLowLatency = bridge.raw (LOW_LATENCY) >= 0.5f;

    classic.prepare (sampleRate, configuredOversampling);
    experimental.setLowLatency (configuredLowLatency);
    experimental.prepare (sampleRate, configuredOversampling);
    cinema.prepare (sampleRate, configuredOversampling);
    router.prepare (sampleRate);
    master.prepare (sampleRate, configuredOversampling, router.getLatencySamples());
    modMatrix.prepare (sampleRate);
    modOffsets.fill (0.f);

    const int latency = router.getLatencySamples() + master.getLatencySamples();
    for (auto& d : hostBypassDelay) d.prepare (latency + 8);
    setLatencySamples (latency);
    shared.latencySamples.store (latency);
    prepared = true;
}

void TapecraftProcessor::parameterChanged (const juce::String&, float)
{
    triggerAsyncUpdate();   // re-configuration happens on the message thread
}

void TapecraftProcessor::handleAsyncUpdate()
{
    if (! prepared) return;
    const int os = (int) std::lround (bridge.raw (OVERSAMPLING));
    const bool ll = bridge.raw (LOW_LATENCY) >= 0.5f;
    if (os == configuredOversampling && ll == configuredLowLatency) return;

    suspendProcessing (true);       // waits for the audio callback lock; no DSP runs while re-preparing
    prepareInternal (currentSampleRate);
    suspendProcessing (false);
}

void TapecraftProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // host bypass: keep the output latency-aligned with the processed signal
    const int lat = getLatencySamples();
    for (int c = 0; c < juce::jmin (2, buffer.getNumChannels()); ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            hostBypassDelay[c].push (d[i]);
            d[i] = hostBypassDelay[c].readInt (lat);
        }
    }
}

void TapecraftProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const auto t0 = juce::Time::getHighResolutionTicks();

    const int numSamples = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c) buffer.clear (c, 0, numSamples);
    if (numOut == 0 || numSamples == 0) return;

    midiLearn->processMidi (midi);

    // ---- transport
    ProcessContext ctx;
    ctx.p = &values;
    ctx.sampleRate = currentSampleRate;
    double ppqStart = 0.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) ctx.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition()) { ppqStart = *ppq; ctx.ppqValid = true; }
            ctx.isPlaying = pos->getIsPlaying();
        }
    }
    const bool justStarted = ctx.isPlaying && ! wasPlaying;
    wasPlaying = ctx.isPlaying;

    float* outL = buffer.getWritePointer (0);
    float* outR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    const float* srcL = numIn > 0 ? buffer.getReadPointer (0) : nullptr;
    const float* srcR = numIn > 1 ? buffer.getReadPointer (1) : srcL;

    for (int pos = 0; pos < numSamples; pos += kControlBlock)
    {
        const int n = juce::jmin (kControlBlock, numSamples - pos);
        float inPeak = 0.f;
        for (int i = 0; i < n; ++i)
        {
            inL[(size_t) i] = srcL != nullptr ? srcL[pos + i] : 0.f;
            inR[(size_t) i] = srcR != nullptr ? srcR[pos + i] : 0.f;
            inPeak = juce::jmax (inPeak, std::abs (inL[(size_t) i]), std::abs (inR[(size_t) i]));
        }

        ctx.numSamples = n;
        ctx.ppq = ppqStart + (double) pos / ctx.samplesPerBeat();
        ctx.transportJustStarted = justStarted && pos == 0;

        modMatrix.process (bridge, ctx, inPeak, lastMixPeak, midiLearn->ccValues(), modOffsets.data(), n, &shared);
        bridge.update (values, modOffsets.data());
        if (pos == 0)
            for (int dst : modDestinations())
                if (dst >= 0)
                    shared.modulatedNorm[(size_t) dst].store (modOffsets[(size_t) dst] != 0.f
                                                                  ? bridge.parameter (dst)->convertTo0to1 (values[dst]) : -1.f,
                                                              std::memory_order_relaxed);

        sends.clear (n);
        router.process (inL.data(), inR.data(), mixL.data(), mixR.data(), sends, n, ctx);

        lastMixPeak = 0.f;
        for (int i = 0; i < n; ++i)
            lastMixPeak = juce::jmax (lastMixPeak, std::abs (mixL[(size_t) i]), std::abs (mixR[(size_t) i]));

        master.process (mixL.data(), mixR.data(), inL.data(), inR.data(), sends, n, ctx);

        if (outR != nullptr)
        {
            std::copy (mixL.begin(), mixL.begin() + n, outL + pos);
            std::copy (mixR.begin(), mixR.begin() + n, outR + pos);
        }
        else
        {
            for (int i = 0; i < n; ++i) outL[pos + i] = 0.5f * (mixL[(size_t) i] + mixR[(size_t) i]);
        }
    }

    shared.classicTransportSpeed.store (classic.getTransportSpeed(), std::memory_order_relaxed);

    const double elapsed = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
    const double budget = (double) numSamples / currentSampleRate;
    const float load = (float) (elapsed / juce::jmax (1.0e-9, budget));
    const float old = shared.cpuLoad.load (std::memory_order_relaxed);
    shared.cpuLoad.store (old + (load - old) * 0.1f, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* TapecraftProcessor::createEditor()
{
    return new TapecraftEditor (*this);
}

void TapecraftProcessor::saveExtra (juce::ValueTree& t) const
{
    t.appendChild (midiLearn->toValueTree(), nullptr);
    session->saveTo (t);
}

void TapecraftProcessor::loadExtra (const juce::ValueTree& t)
{
    auto mm = t.getChildWithName ("MIDIMAP");
    if (mm.isValid()) midiLearn->fromValueTree (mm);
    session->loadFrom (t);
}

void TapecraftProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("TAPECRAFT_SESSION");
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("uiScale", uiScale, nullptr);
    root.setProperty ("preset", presets->currentName(), nullptr);
    root.appendChild (apvts.copyState(), nullptr);
    saveExtra (root);
    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void TapecraftProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("TAPECRAFT_SESSION")) return;
    auto state = root.getChildWithName (apvts.state.getType());
    if (state.isValid()) apvts.replaceState (state.createCopy());
    uiScale = juce::jlimit (0.5f, 1.5f, (float) root.getProperty ("uiScale", 1.0f));
    loadExtra (root);
}

} // namespace tc

// JUCE plugin entry point
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new tc::TapecraftProcessor();
}
