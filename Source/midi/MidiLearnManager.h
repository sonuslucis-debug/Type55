#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/*
    MIDI CC to parameter mappings.

    Right-click a control and choose MIDI Learn, then move a controller. Mappings are stored
    in the APVTS state (not in presets), so they survive patch changes and host sessions.
*/
class MidiLearnManager
{
public:
    explicit MidiLearnManager (juce::AudioProcessorValueTreeState&);

    void startLearning (const juce::String& parameterID);
    void cancelLearning();

    bool isLearning() const noexcept { return learning.isNotEmpty(); }
    juce::String getLearningParameter() const { return learning; }

    void handleController (int controllerNumber, int midiChannel, int value);

    bool hasMapping (const juce::String& parameterID) const;
    juce::String getMappingDescription (const juce::String& parameterID) const;
    void clearMapping (const juce::String& parameterID);

    void restoreFromState();
    void saveToState();

private:
    struct Mapping
    {
        juce::String parameterID;
        int controllerNumber = 0;
        int midiChannel = 1;
    };

    juce::AudioProcessorValueTreeState& state;
    std::vector<Mapping> mappings;
    juce::String learning;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiLearnManager)
};
