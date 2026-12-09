#include "Type55LookAndFeel.h"

namespace
{
    void drawKnurledRing (juce::Graphics& g, juce::Rectangle<float> body)
    {
        const auto centre = body.getCentre();
        const auto outer = body.getWidth() * 0.5f;
        const auto inner = outer * 0.61f;

        g.setColour (Palette::knobBottom.withAlpha (0.55f));

        constexpr int ridges = 44;

        for (int i = 0; i < ridges; ++i)
        {
            const auto angle = juce::MathConstants<float>::twoPi * (float) i / (float) ridges;
            const auto dx = std::sin (angle);
            const auto dy = -std::cos (angle);

            g.drawLine (centre.x + dx * inner, centre.y + dy * inner,
                        centre.x + dx * outer, centre.y + dy * outer, 0.7f);
        }
    }
}

void Type55LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider&)
{
    auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto centre = area.getCentre();

    // Tick marks around the knob
    const auto tickRadius = radius;
    const auto knobRadius = radius * 42.0f / 58.0f;

    g.setColour (Palette::legendMuted.withAlpha (0.65f));

    for (int i = 0; i < 11; ++i)
    {
        const auto angle = rotaryStartAngle
                            + (rotaryEndAngle - rotaryStartAngle) * (float) i / 10.0f;
        const auto dx = std::sin (angle);
        const auto dy = -std::cos (angle);

        g.drawLine (centre.x + dx * (tickRadius - 4.0f), centre.y + dy * (tickRadius - 4.0f),
                    centre.x + dx * tickRadius, centre.y + dy * tickRadius, 0.9f);
    }

    // Rim
    g.setColour (Palette::legend.withAlpha (0.28f));
    g.fillEllipse (juce::Rectangle<float> (knobRadius * 2.0f + 2.0f, knobRadius * 2.0f + 2.0f)
                       .withCentre (centre));

    // Body
    auto body = juce::Rectangle<float> (knobRadius * 2.0f, knobRadius * 2.0f).withCentre (centre);

    juce::ColourGradient bodyGradient (Palette::knobTop, centre.x - knobRadius * 0.4f, body.getY(),
                                       Palette::knobBottom, centre.x, body.getBottom(), false);
    bodyGradient.addColour (0.55, Palette::knobMid);
    g.setGradientFill (bodyGradient);
    g.fillEllipse (body);

    drawKnurledRing (g, body.reduced (1.0f));

    // Highlight
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (body.reduced (1.0f), 1.0f);

    // Pointer
    const auto angle = rotaryStartAngle
                        + (rotaryEndAngle - rotaryStartAngle) * sliderPos;
    const auto pointerLength = knobRadius * 0.85f;
    const auto pointerWidth = 2.2f;

    juce::Path pointer;
    pointer.addRoundedRectangle (-pointerWidth * 0.5f, -pointerLength,
                                 pointerWidth, pointerLength * 0.62f, pointerWidth * 0.5f);

    g.setColour (Palette::knobPointer);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void Type55LookAndFeel::drawFader (juce::Graphics& g, juce::Rectangle<float> area, float position01)
{
    const auto trackWidth = 16.0f;
    const auto capWidth = juce::jmin (area.getWidth() - 4.0f, 32.0f);
    const auto capHeight = 17.0f;

    const auto top = area.getY() + 8.0f;
    const auto bottom = area.getBottom() - 8.0f;
    const auto travel = bottom - top - capHeight;

    auto track = juce::Rectangle<float> (area.getCentreX() - trackWidth * 0.5f, top,
                                         trackWidth, bottom - top);

    juce::ColourGradient trackGradient (juce::Colour (0xffb8b2a5), 0.0f, track.getY(),
                                        juce::Colour (0xff837e73), 0.0f, track.getBottom(), false);
    trackGradient.addColour (0.45, juce::Colour (0xffa09a8e));
    g.setGradientFill (trackGradient);
    g.fillRoundedRectangle (track, 3.0f);

    auto slot = track.reduced (5.0f, 0.0f).withTrimmedTop (1.0f).withTrimmedBottom (1.0f);
    g.setColour (juce::Colour (0xff242527));
    g.fillRoundedRectangle (slot, 1.5f);

    // Tick pairs
    g.setColour (Palette::legendMuted.withAlpha (0.7f));

    for (int i = 0; i < 5; ++i)
    {
        const auto y = top + (bottom - top) * (float) i / 4.0f;
        g.drawLine (track.getX() - 5.0f, y, track.getX() - 1.5f, y, 0.9f);
        g.drawLine (track.getRight() + 1.5f, y, track.getRight() + 5.0f, y, 0.9f);
    }

    // Cap
    const auto capY = top + travel * (1.0f - position01);
    juce::Rectangle<float> cap (area.getCentreX() - capWidth * 0.5f, capY, capWidth, capHeight);

    juce::ColourGradient capGradient (juce::Colour (0xffddd7c9), 0.0f, cap.getY(),
                                      juce::Colour (0xff726d63), 0.0f, cap.getBottom(), false);
    capGradient.addColour (0.36, juce::Colour (0xffbdb7aa));
    capGradient.addColour (0.64, juce::Colour (0xff948e82));
    g.setGradientFill (capGradient);
    g.fillRoundedRectangle (cap, 2.0f);

    g.setColour (juce::Colour (0xff575349));
    g.drawRoundedRectangle (cap.reduced (0.5f), 2.0f, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawHorizontalLine ((int) (cap.getY() + 1.5f), cap.getX() + 2.0f, cap.getRight() - 2.0f);

    g.setColour (juce::Colour (0xff3a3730).withAlpha (0.8f));
    g.drawHorizontalLine ((int) cap.getCentreY(), cap.getX() + 4.0f, cap.getRight() - 4.0f);
}

void Type55LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float, float, float,
                                          juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearVertical)
        return; // Only vertical faders appear on the faceplate.

    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto position = (float) slider.valueToProportionOfLength (slider.getValue());

    drawFader (g, area, juce::jlimit (0.0f, 1.0f, position));
}
