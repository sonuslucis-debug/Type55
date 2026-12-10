#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "dsp/Type55Engine.h"
#include "midi/MidiLearnManager.h"
#include "presets/PresetManager.h"
#include "tuning/TuningManager.h"

#include <atomic>
#include <unordered_map>

class Type55AudioProcessor final : public juce::AudioProcessor
{
public:
    Type55AudioProcessor();
    ~Type55AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override        { return true; }
    bool producesMidi() const override       { return false; }
    bool isMidiEffect() const override       { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override                            { return 1; }
    int getCurrentProgram() override                         { return 0; }
    void setCurrentProgram (int) override                    {}
    const juce::String getProgramName (int) override         { return "INIT PATCH"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }

    PresetManager& getPresetManager() noexcept { return presetManager; }

    MidiLearnManager& getMidiLearnManager() noexcept { return midiLearnManager; }

    TuningManager& getTuningManager() noexcept { return tuningManager; }

    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }

    void setPitchWheel (float value) noexcept { pitchWheel.store (juce::jlimit (-1.0f, 1.0f, value)); }
    float getPitchWheel() const noexcept      { return pitchWheel.load(); }

    void setModWheel (float value) noexcept   { modWheel.store (juce::jlimit (0.0f, 1.0f, value)); }
    float getModWheel() const noexcept        { return modWheel.load(); }

    float getMeterLevel (int channel) const noexcept { return engine.getMeterLevel (channel); }

    void readScope (int tap, float* destination, int count) const noexcept
    {
        engine.readScope (tap, destination, count);
    }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void cacheParameterPointers();
    float value (const char* id) const;

    type55::Params buildParams() const;

    juce::AudioProcessorValueTreeState apvts;

    PresetManager presetManager;

    MidiLearnManager midiLearnManager;

    TuningManager tuningManager;

    std::unordered_map<juce::String, std::atomic<float>*> paramPointers;

    juce::MidiKeyboardState keyboardState;

    std::atomic<float> pitchWheel { 0.0f };
    std::atomic<float> modWheel { 0.0f };

    type55::Engine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Type55AudioProcessor)
};
