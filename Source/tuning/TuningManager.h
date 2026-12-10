#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "../dsp/Type55Engine.h"

/*
    Tuning systems: 12-tone equal, 12-tone just, or a Scala .scl file.

    The active scale is stored in the plugin state (not in presets), so a tuning survives
    patch changes and sessions.
*/
class TuningManager
{
public:
    explicit TuningManager (juce::AudioProcessorValueTreeState&);

    bool loadScalaFile (const juce::File& file);
    void restoreFromState();

    // Copies the active scale into the per-block engine snapshot.
    void fill (type55::Params&) const;

    juce::String getScaleName() const { return scaleName; }

    static juce::Result parseScala (const juce::File&, std::vector<float>& cents, juce::String& name);

private:
    void saveToState();

    juce::AudioProcessorValueTreeState& state;
    std::vector<float> scaleCents;
    juce::String scaleName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningManager)
};
