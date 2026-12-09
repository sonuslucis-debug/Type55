#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/Faceplate.h"

class Type55AudioProcessor;

/*
    Thin container: the faceplate is authored at 1520 x 1142 and scaled as one transform,
    so every control, font and stroke scales together.
*/
class Type55AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit Type55AudioProcessorEditor (Type55AudioProcessor&);
    ~Type55AudioProcessorEditor() override = default;

    void resized() override;

private:
    Type55AudioProcessor& processorRef;
    Faceplate faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Type55AudioProcessorEditor)
};
