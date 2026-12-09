#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Palette.h"

/*
    Draws the Type 55 hardware look: knurled bakelite knobs and tape-machine faders.
    Geometry follows docs/Type55-Layout-Spec.md section 8, in design units.
*/
class Type55LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Type55LookAndFeel() = default;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

private:
    void drawFader (juce::Graphics&, juce::Rectangle<float> area, float position01);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Type55LookAndFeel)
};
