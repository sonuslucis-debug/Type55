#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Type55LookAndFeel.h"

#include "../midi/MidiLearnManager.h"

/*
    One printed section of the faceplate: accent rule, wash, title, number, divider
    and a fixed grid of controls. Geometry follows the locked layout spec.
*/
class Section final : public juce::Component
{
public:
    Section (juce::AudioProcessorValueTreeState& state,
             Type55LookAndFeel& lookAndFeel,
             MidiLearnManager& midiLearn,
             int sectionNumber,
             const juce::String& sectionTitle,
             juce::Colour accentColour,
             juce::Colour washTop,
             juce::Colour washMid,
             int gridColumns,
             float faderColumnWidth);

    void addKnob   (int col, int tier, const juce::String& parameterID, const juce::String& label,
                    bool extendedControl = false);
    void addFader  (int col, const juce::String& parameterID, const juce::StringArray& label,
                    bool extendedControl = false);
    void addChoice (int col, int tier, const juce::String& parameterID,
                    const juce::StringArray& choices, const juce::StringArray& label,
                    bool extendedControl = false);
    void addToggle (int col, int tier, const juce::String& parameterID, const juce::String& label,
                    bool extendedControl = false, const juce::String& offLabel = {});

    // Shifts a control and its label horizontally, e.g. to centre a stacked pair in a wide cell.
    void setControlXOffset (int col, int tier, float offset);

    // Dims and disables the extended controls (Vintage mode).
    void setExtendedControlsEnabled (bool enabled);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum class Kind { knob, fader, choice, toggle };

    struct Item
    {
        Kind kind = Kind::knob;
        int col = 0;
        int tier = 1;
        juce::Component* component = nullptr;
        juce::StringArray label;
        juce::String offLabel;
        juce::Rectangle<int> labelBounds;
        float xOffset = 0.0f;
        bool extended = false;
    };

    juce::AudioProcessorValueTreeState& state;
    Type55LookAndFeel& lookAndFeel;
    MidiLearnManager& midiLearn;

    int number = 0;
    juce::String title;
    juce::Colour accent;
    juce::Colour washStart;
    juce::Colour washEnd;
    int columns = 1;
    float faderWidth = 0.0f;

    juce::OwnedArray<juce::Component> components;
    std::vector<Item> items;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Section)
};
