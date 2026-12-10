#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Controls.h"
#include "ExtendedOverlay.h"
#include "Keyboard.h"
#include "MeterDisplay.h"
#include "PresetDisplay.h"
#include "Section.h"
#include "Type55LookAndFeel.h"

class Type55AudioProcessor;

/*
    The complete faceplate at 1:1 design units (1520 x 1142).
    The editor scales this component as a single transform.
*/
class Faceplate final : public juce::Component
{
public:
    explicit Faceplate (Type55AudioProcessor&);
    ~Faceplate() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void buildSections();
    void updateVintageState (bool vintageOn);

    void paintChassis (juce::Graphics&);
    void paintFaceplate (juce::Graphics&);
    void paintHeader (juce::Graphics&);
    void paintProgramWindow (juce::Graphics&);
    void paintUtility (juce::Graphics&);
    void paintModelPlate (juce::Graphics&);
    void paintKeybed (juce::Graphics&);
    void paintWheels (juce::Graphics&);

    juce::Rectangle<float> keybedArea() const;
    juce::Rectangle<float> keysArea() const;
    juce::Rectangle<float> wheelArea (int which) const;

    Type55AudioProcessor& processorRef;
    Type55LookAndFeel lookAndFeel;
    Keyboard keyboard;
    juce::OwnedArray<Section> sections;
    std::unique_ptr<MeterDisplay> meterLeft, meterRight;
    std::unique_ptr<ExtendedOverlay> overlay;
    std::unique_ptr<PresetDisplay> presetDisplay;
    MetalButton extendedButton { "EXTENDED" };
    MetalButton prevPresetButton { juce::String::fromUTF8 ("\xe2\x80\xb9"), 14.0f };
    MetalButton nextPresetButton { juce::String::fromUTF8 ("\xe2\x80\xba"), 14.0f };
    std::unique_ptr<juce::ParameterAttachment> vintageAttachment;

    int draggingWheel = 0;
    float dragStartValue = 0.0f;
    float dragStartY = 0.0f;
    float pitchValue = 0.0f;
    float modValue = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Faceplate)
};
