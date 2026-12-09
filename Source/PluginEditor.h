#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/Palette.h"
#include "ui/PanelMetrics.h"

class Type55AudioProcessor;

/*
    Phase 1 editor: the locked canvas, chassis, faceplate, header and keybed shell.
    Sections and controls are added in Phase 2 from docs/Type55-Layout-Spec.md.
*/
class Type55AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit Type55AudioProcessorEditor (Type55AudioProcessor&);
    ~Type55AudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;

private:
    void paintChassis (juce::Graphics&);
    void paintFaceplate (juce::Graphics&);
    void paintHeader (juce::Graphics&);
    void paintKeybed (juce::Graphics&);

    static juce::Font uiFont (float height, bool bold = false);

    Type55AudioProcessor& processorRef;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Type55AudioProcessorEditor)
};
