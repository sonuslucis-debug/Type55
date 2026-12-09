#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/Keyboard.h"
#include "ui/Palette.h"
#include "ui/PanelMetrics.h"

class Type55AudioProcessor;

/*
    Editor for the locked Type 55 faceplate.

    Phase 2 draws the chassis, header and keybed, and hosts the playable keyboard and the
    pitch/mod wheels. Section controls are added next, from docs/Type55-Layout-Spec.md.
*/
class Type55AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit Type55AudioProcessorEditor (Type55AudioProcessor&);
    ~Type55AudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void paintChassis (juce::Graphics&);
    void paintFaceplate (juce::Graphics&);
    void paintHeader (juce::Graphics&);
    void paintKeybed (juce::Graphics&);
    void paintWheels (juce::Graphics&);

    static juce::Font uiFont (float height, bool bold = false);

    float designScale() const;

    juce::Rectangle<float> keybedArea() const;   // design units
    juce::Rectangle<float> keysArea() const;     // design units
    juce::Rectangle<float> wheelArea (int which) const;

    Type55AudioProcessor& processorRef;

    Keyboard keyboard;

    int draggingWheel = 0;      // 0 none, 1 pitch, 2 mod
    float dragStartValue = 0.0f;
    float dragStartY = 0.0f;
    float pitchValue = 0.0f;
    float modValue = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Type55AudioProcessorEditor)
};
