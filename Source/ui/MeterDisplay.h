#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

class Type55AudioProcessor;

/*
    The meter window in the header. It shows a backlit VU meter, or - after a click -
    an oscilloscope of one of the voice taps. Clicking cycles:

        VU -> VCO 1 -> VCO 2 -> VCF 1 -> VCF 2 -> VCA 1 -> VCA 2 -> VU
*/
class MeterDisplay final : public juce::Component,
                           private juce::Timer
{
public:
    enum class Mode { vu, vco1, vco2, vcf1, vcf2, vca1, vca2 };

    MeterDisplay (Type55AudioProcessor&, int meterNumber, Mode initialMode = Mode::vu);
    ~MeterDisplay() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    Mode getMode() const noexcept { return mode; }
    void setMode (Mode newMode);

private:
    void timerCallback() override;

    void drawFace (juce::Graphics&);
    void drawDial (juce::Graphics&);
    void drawScope (juce::Graphics&);
    void drawLabel (juce::Graphics&);

    static float valueForLevel (float rms);
    static float angleForValue (float value);
    static juce::String labelFor (Mode);

    Type55AudioProcessor& processor;
    int channel = 1;
    Mode mode = Mode::vu;

    float displayed = 0.0f;
    std::array<float, 1024> samples {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterDisplay)
};
