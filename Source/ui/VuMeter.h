#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

/*
    Backlit VU meter, drawn to the geometry in docs/Type55-Layout-Spec.md section 11:
    206 x 88 face plus a channel label, pivot 57 du below the face, R118 scale,
    -41 to +41 degree sweep and a red zone from 0 to +3.
*/
class VuMeter final : public juce::Component,
                      private juce::Timer
{
public:
    VuMeter (juce::String channelLabel, std::function<float()> levelProvider);
    ~VuMeter() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    static float angleForValue (float value);
    static float valueForLevel (float rms);

    juce::String label;
    std::function<float()> getLevel;
    float displayed = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VuMeter)
};
