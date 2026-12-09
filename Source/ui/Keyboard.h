#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <vector>

/*
    Three-octave keybed (C2-B4) matching the layout spec. Notes are fed through the
    processor's MidiKeyboardState, so the on-screen keys and incoming MIDI share one path.
*/
class Keyboard final : public juce::Component,
                       private juce::MidiKeyboardState::Listener
{
public:
    explicit Keyboard (juce::MidiKeyboardState& stateToUse);
    ~Keyboard() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Key
    {
        juce::Rectangle<float> bounds;
        int note = 0;
        bool black = false;
    };

    void rebuildKeys();
    int noteAt (juce::Point<float> position) const;

    void handleNoteOn (juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity) override;

    juce::MidiKeyboardState& state;
    std::vector<Key> keys;
    int lowestNote = 36;   // C2
    int highestNote = 71;  // B4
    int mouseNote = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Keyboard)
};
