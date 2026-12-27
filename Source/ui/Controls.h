#pragma once

#include <functional>

#include <juce_audio_processors/juce_audio_processors.h>

#include "../midi/MidiLearnManager.h"

/*
    Parameter-bound controls. Each owns its APVTS attachment, so sections only
    position them.
*/

class ParamKnob final : public juce::Slider
{
public:
    ParamKnob (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
               MidiLearnManager& midiLearnToUse);

    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    MidiLearnManager& midiLearn;
    juce::String parameterID;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamKnob)
};

class ParamFader final : public juce::Slider
{
public:
    ParamFader (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
                MidiLearnManager& midiLearnToUse);

    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    MidiLearnManager& midiLearn;
    juce::String parameterID;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamFader)
};

class ParamChoice final : public juce::Component
{
public:
    ParamChoice (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
                 const juce::StringArray& choicesToUse, MidiLearnManager& midiLearnToUse,
                 float textScale = 1.0f);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    int getSegmentCount() const noexcept { return juce::jmax (1, choices.size()); }

private:
    juce::StringArray choices;
    juce::ParameterAttachment attachment;
    MidiLearnManager& midiLearn;
    juce::String parameterID;
    int currentIndex = 0;
    float textScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamChoice)
};

class ParamToggle final : public juce::Component
{
public:
    ParamToggle (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
                 MidiLearnManager& midiLearnToUse, float artScale = 1.0f,
                 std::function<void()> stateChanged = {});

    bool isOn() const noexcept { return on; }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::ParameterAttachment attachment;
    MidiLearnManager& midiLearn;
    juce::String parameterID;
    std::function<void()> onStateChanged;
    bool on = false;
    float scale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamToggle)
};

/*  A small metal utility key, e.g. EXTENDED. */
class MetalButton final : public juce::Button
{
public:
    explicit MetalButton (const juce::String& buttonText, float textHeight = 12.0f);

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    float labelHeight = 12.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MetalButton)
};

/*  Horizontal calibration fader used in the Extended dialog. */
class ParamSliderH final : public juce::Component
{
public:
    ParamSliderH (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
                  MidiLearnManager& midiLearnToUse);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void setFromPosition (float x);

    juce::RangedAudioParameter* parameter = nullptr;
    juce::ParameterAttachment attachment;
    MidiLearnManager& midiLearn;
    juce::String parameterID;
    float value = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamSliderH)
};

/*  Stepper for integer-valued parameters (octave, transpose, channel...). */
class ParamStepper final : public juce::Component
{
public:
    ParamStepper (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
                  MidiLearnManager& midiLearnToUse, bool showOmniWhenZero = false,
                  bool showNoteNames = false);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void nudge (int direction);

    juce::RangedAudioParameter* parameter = nullptr;
    juce::ParameterAttachment attachment;
    MidiLearnManager& midiLearn;
    juce::String parameterID;
    float value = 0.0f;
    bool omniAtZero = false;
    bool noteNames = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamStepper)
};
