// TAPECRAFT — Multi-Engine Tape Processor
// PluginProcessor: owns the parameter state and wires the subsystems together.
// The heavy lifting lives in independent modules (engines, router/mixer, master section, mod matrix).
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "ParamBridge.h"
#include "SharedState.h"
#include "MidiLearn.h"
#include "PresetManager.h"
#include "SessionTools.h"
#include "../Engines/Classic/ClassicEngine.h"
#include "../Engines/Experimental/ExperimentalEngine.h"
#include "../Engines/Cinema/CinemaEngine.h"
#include "../Routing/Router.h"
#include "../MasterEffects/MasterSection.h"
#include "../Modulation/ModMatrix.h"

namespace tc
{

class TapecraftProcessor : public juce::AudioProcessor,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater
{
public:
    TapecraftProcessor();
    ~TapecraftProcessor() override;

    // ---- AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TAPECRAFT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presets->currentName(); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bridge.parameter (GLOBAL_BYPASS); }

    // ---- accessors for the editor
    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }
    ParamBridge& getBridge() noexcept { return bridge; }
    SharedState& getShared() noexcept { return shared; }
    MidiLearn& getMidiLearn() noexcept { return *midiLearn; }
    PresetManager& getPresets() noexcept { return *presets; }
    SessionTools& getSession() noexcept { return *session; }
    juce::RangedAudioParameter* param (int index) const noexcept { return bridge.parameter (index); }

    float uiScale = 1.0f;          // persisted with the session
    int advancedTab = 0;

private:
    void parameterChanged (const juce::String& id, float value) override;
    void handleAsyncUpdate() override;
    void prepareInternal (double sampleRate);
    void saveExtra (juce::ValueTree& t) const;
    void loadExtra (const juce::ValueTree& t);

    juce::AudioProcessorValueTreeState apvts;
    ParamBridge bridge;
    SharedState shared;
    std::unique_ptr<MidiLearn> midiLearn;
    std::unique_ptr<PresetManager> presets;
    std::unique_ptr<SessionTools> session;

    ClassicEngine classic;
    ExperimentalEngine experimental;
    CinemaEngine cinema;
    Router router;
    MasterSection master;
    ModMatrix modMatrix;

    ParamValues values;
    std::array<float, kNumParams> modOffsets {};
    SendBuses sends;
    std::array<float, kControlBlock> inL {}, inR {}, mixL {}, mixR {};
    dsp::DelayLine hostBypassDelay[2];

    double currentSampleRate = 48000.0;
    int configuredOversampling = -1;
    bool configuredLowLatency = false;
    bool wasPlaying = false;
    float lastMixPeak = 0.f;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapecraftProcessor)
};

} // namespace tc
