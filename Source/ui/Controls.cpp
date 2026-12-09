#include "Controls.h"
#include "Fonts.h"
#include "Palette.h"

namespace
{
    juce::RangedAudioParameter* parameterFor (juce::AudioProcessorValueTreeState& state,
                                              const juce::String& parameterID)
    {
        if (auto* parameter = state.getParameter (parameterID))
            return parameter;

        jassertfalse;
        return nullptr;
    }
}

ParamKnob::ParamKnob (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID)
    : attachment (state, parameterID, *this)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                         juce::MathConstants<float>::pi * 2.75f,
                         true);
    setVelocityBasedMode (false);
    setMouseDragSensitivity (150);

    if (auto* parameter = parameterFor (state, parameterID))
        setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
}

ParamFader::ParamFader (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID)
    : attachment (state, parameterID, *this)
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setVelocityBasedMode (false);
    setMouseDragSensitivity (180);

    if (auto* parameter = parameterFor (state, parameterID))
        setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
}

ParamChoice::ParamChoice (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID,
                          const juce::StringArray& choicesToUse)
    : choices (choicesToUse),
      attachment (*parameterFor (state, parameterID),
                  [this] (float newValue)
                  {
                      currentIndex = juce::roundToInt (newValue);
                      repaint();
                  })
{
    attachment.sendInitialUpdate();
}

void ParamChoice::paint (juce::Graphics& g)
{
    const auto count = juce::jmax (1, choices.size());
    const auto area = getLocalBounds().toFloat();
    const auto segmentWidth = area.getWidth() / (float) count;

    g.setColour (juce::Colour (0xff8e8a80));
    g.drawRoundedRectangle (area.reduced (0.5f), 2.0f, 1.0f);

    for (int i = 0; i < count; ++i)
    {
        auto segment = juce::Rectangle<float> (area.getX() + segmentWidth * (float) i,
                                               area.getY(), segmentWidth, area.getHeight())
                           .reduced (0.5f);

        const auto active = i == currentIndex;

        if (active)
        {
            juce::ColourGradient gradient (juce::Colour (0xff35373b), 0.0f, segment.getY(),
                                           juce::Colour (0xff1d1f22), 0.0f, segment.getBottom(),
                                           false);
            g.setGradientFill (gradient);
        }
        else
        {
            juce::ColourGradient gradient (juce::Colour (0xffe0dbd0), 0.0f, segment.getY(),
                                           juce::Colour (0xffc9c4b8), 0.0f, segment.getBottom(),
                                           false);
            g.setGradientFill (gradient);
        }

        g.fillRect (segment);

        if (i > 0)
        {
            g.setColour (juce::Colour (0xff9a958a));
            g.drawVerticalLine ((int) segment.getX(), segment.getY() + 1.0f, segment.getBottom() - 1.0f);
        }

        g.setColour (active ? juce::Colour (0xffeae5d8) : juce::Colour (0xff5a5c5e));
        g.setFont (type55::ui::font (7.0f, true));
        g.drawText (choices[i], segment, juce::Justification::centred, false);
    }
}

void ParamChoice::mouseDown (const juce::MouseEvent& event)
{
    const auto count = juce::jmax (1, choices.size());
    const auto index = juce::jlimit (0, count - 1,
                                     (int) (event.position.x / juce::jmax (1.0f, (float) getWidth())
                                            * (float) count));

    if (index != currentIndex)
        attachment.setValueAsCompleteGesture ((float) index);
}

ParamToggle::ParamToggle (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID)
    : attachment (*parameterFor (state, parameterID),
                  [this] (float newValue)
                  {
                      isOn = newValue > 0.5f;
                      repaint();
                  })
{
    attachment.sendInitialUpdate();
}

void ParamToggle::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const auto centre = area.getCentre();

    auto base = juce::Rectangle<float> (34.0f, 22.0f).withCentre (centre);

    juce::ColourGradient baseGradient (juce::Colour (0xffaca69a), 0.0f, base.getY(),
                                       juce::Colour (0xff655f56), 0.0f, base.getBottom(), false);
    baseGradient.addColour (0.45, juce::Colour (0xff8b857a));
    g.setGradientFill (baseGradient);
    g.fillRoundedRectangle (base, 3.0f);

    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawRoundedRectangle (base.reduced (0.5f), 3.0f, 1.0f);

    const auto angle = juce::degreesToRadians (isOn ? -24.0f : 24.0f);

    juce::Path lever;
    lever.addRoundedRectangle (-2.0f, -8.0f, 4.0f, 16.0f, 1.5f);

    juce::ColourGradient leverGradient (juce::Colour (0xfff1ecdf), centre.x, centre.y - 8.0f,
                                        juce::Colour (0xff837d72), centre.x, centre.y + 8.0f,
                                        false);
    leverGradient.addColour (0.45, juce::Colour (0xffc2bcaf));

    g.setGradientFill (leverGradient);
    g.fillPath (lever, juce::AffineTransform::rotation (angle).translated (centre));

    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.strokePath (lever, juce::PathStrokeType (0.8f),
                  juce::AffineTransform::rotation (angle).translated (centre));
}

void ParamToggle::mouseDown (const juce::MouseEvent&)
{
    attachment.setValueAsCompleteGesture (isOn ? 0.0f : 1.0f);
}

MetalButton::MetalButton (const juce::String& buttonText)
    : juce::Button (buttonText)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void MetalButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);

    juce::ColourGradient key (juce::Colour (0xffddd7c9), 0.0f, area.getY(),
                              juce::Colour (0xffaea89a), 0.0f, area.getBottom(), false);
    key.addColour (0.55, juce::Colour (0xffc3bdae));

    g.setGradientFill (key);
    g.fillRoundedRectangle (area, 2.0f);

    g.setColour (juce::Colour (0xff7c776d));
    g.drawRoundedRectangle (area, 2.0f, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawHorizontalLine ((int) area.getY() + 1, area.getX() + 1.0f, area.getRight() - 1.0f);

    if (highlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillRoundedRectangle (area, 2.0f);
    }

    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        g.fillRoundedRectangle (area, 2.0f);
    }

    g.setColour (juce::Colour (0xff3a3c3e));
    g.setFont (type55::ui::font (6.2f, true));
    g.drawText (getButtonText(), area, juce::Justification::centred, false);
}
