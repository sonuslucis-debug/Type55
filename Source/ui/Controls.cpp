#include "Controls.h"
#include "Fonts.h"
#include "MidiLearnMenu.h"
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

ParamKnob::ParamKnob (juce::AudioProcessorValueTreeState& state, const juce::String& parameterIDToUse,
                      MidiLearnManager& midiLearnToUse)
    : attachment (state, parameterIDToUse, *this),
      midiLearn (midiLearnToUse),
      parameterID (parameterIDToUse)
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

void ParamKnob::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMidiLearnMenu (*this, midiLearn, parameterID);
        return;
    }

    juce::Slider::mouseDown (event);
}

ParamFader::ParamFader (juce::AudioProcessorValueTreeState& state, const juce::String& parameterIDToUse,
                        MidiLearnManager& midiLearnToUse)
    : attachment (state, parameterIDToUse, *this),
      midiLearn (midiLearnToUse),
      parameterID (parameterIDToUse)
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setVelocityBasedMode (false);
    setMouseDragSensitivity (180);

    if (auto* parameter = parameterFor (state, parameterID))
        setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
}

void ParamFader::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMidiLearnMenu (*this, midiLearn, parameterID);
        return;
    }

    juce::Slider::mouseDown (event);
}

ParamChoice::ParamChoice (juce::AudioProcessorValueTreeState& state, const juce::String& parameterIDToUse,
                          const juce::StringArray& choicesToUse, MidiLearnManager& midiLearnToUse,
                          float scaleForText)
    : choices (choicesToUse),
      attachment (*parameterFor (state, parameterIDToUse),
                  [this] (float newValue)
                  {
                      currentIndex = juce::roundToInt (newValue);
                      repaint();
                  }),
      midiLearn (midiLearnToUse),
      parameterID (parameterIDToUse),
      textScale (scaleForText)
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
        g.setFont (type55::ui::fittedFont (type55::ui::font (12.0f * textScale, true),
                                           choices[i], segment.getWidth() - 4.0f, 0.55f));
        g.drawText (choices[i], segment, juce::Justification::centred, false);
    }
}

void ParamChoice::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMidiLearnMenu (*this, midiLearn, parameterID);
        return;
    }

    const auto count = juce::jmax (1, choices.size());
    const auto index = juce::jlimit (0, count - 1,
                                     (int) (event.position.x / juce::jmax (1.0f, (float) getWidth())
                                            * (float) count));

    if (index != currentIndex)
        attachment.setValueAsCompleteGesture ((float) index);
}

ParamToggle::ParamToggle (juce::AudioProcessorValueTreeState& state, const juce::String& parameterIDToUse,
                          MidiLearnManager& midiLearnToUse, float artScale,
                          std::function<void()> stateChanged)
    : attachment (*parameterFor (state, parameterIDToUse),
                  [this] (float newValue)
                  {
                      on = newValue > 0.5f;
                      repaint();

                      if (onStateChanged)
                          onStateChanged();
                  }),
      midiLearn (midiLearnToUse),
      parameterID (parameterIDToUse),
      onStateChanged (std::move (stateChanged)),
      scale (artScale)
{
    attachment.sendInitialUpdate();
}

void ParamToggle::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const auto centre = area.getCentre();

    auto base = juce::Rectangle<float> (34.0f * scale, 22.0f * scale).withCentre (centre);

    juce::ColourGradient baseGradient (juce::Colour (0xffaca69a), 0.0f, base.getY(),
                                       juce::Colour (0xff655f56), 0.0f, base.getBottom(), false);
    baseGradient.addColour (0.45, juce::Colour (0xff8b857a));
    g.setGradientFill (baseGradient);
    g.fillRoundedRectangle (base, 3.0f);

    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawRoundedRectangle (base.reduced (0.5f), 3.0f, 1.0f);

    const auto angle = juce::degreesToRadians (on ? -24.0f : 24.0f);

    juce::Path lever;
    lever.addRoundedRectangle (-2.0f * scale, -8.0f * scale, 4.0f * scale, 16.0f * scale,
                               1.5f * scale);

    juce::ColourGradient leverGradient (juce::Colour (0xfff1ecdf), centre.x, centre.y - 8.0f * scale,
                                        juce::Colour (0xff837d72), centre.x, centre.y + 8.0f * scale,
                                        false);
    leverGradient.addColour (0.45, juce::Colour (0xffc2bcaf));

    g.setGradientFill (leverGradient);
    g.fillPath (lever, juce::AffineTransform::rotation (angle).translated (centre));

    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.strokePath (lever, juce::PathStrokeType (0.8f),
                  juce::AffineTransform::rotation (angle).translated (centre));
}

void ParamToggle::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMidiLearnMenu (*this, midiLearn, parameterID);
        return;
    }

    attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f);
}

MetalButton::MetalButton (const juce::String& buttonText, float textHeight)
    : juce::Button (buttonText),
      labelHeight (textHeight)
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
    g.setFont (type55::ui::fittedFont (type55::ui::font (labelHeight, true),
                                       getButtonText(), area.getWidth() - 4.0f, 0.65f));
    g.drawText (getButtonText(), area, juce::Justification::centred, false);
}

ParamSliderH::ParamSliderH (juce::AudioProcessorValueTreeState& state, const juce::String& parameterIDToUse,
                            MidiLearnManager& midiLearnToUse)
    : parameter (parameterFor (state, parameterIDToUse)),
      attachment (*parameter,
                  [this] (float newValue)
                  {
                      value = newValue;
                      repaint();
                  }),
      midiLearn (midiLearnToUse),
      parameterID (parameterIDToUse)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

void ParamSliderH::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const auto trackY = area.getCentreY() - 2.5f;

    juce::Rectangle<float> track (area.getX(), trackY, area.getWidth(), 5.0f);

    juce::ColourGradient trackGradient (juce::Colour (0xffb8b2a5), 0.0f, track.getY(),
                                        juce::Colour (0xff837e73), 0.0f, track.getBottom(), false);
    trackGradient.addColour (0.45, juce::Colour (0xffa09a8e));
    g.setGradientFill (trackGradient);
    g.fillRoundedRectangle (track, 2.5f);

    g.setColour (juce::Colour (0xff242527));
    g.fillRoundedRectangle (track.reduced (3.0f, 1.5f), 1.0f);

    const auto range = parameter != nullptr ? parameter->getNormalisableRange() : juce::NormalisableRange<float>();
    const auto proportion = range.convertTo0to1 (value);

    const auto capX = area.getX() + juce::jlimit (0.0f, 1.0f, proportion)
                                      * (area.getWidth() - 10.0f);

    juce::Rectangle<float> cap (capX, area.getY() + 1.0f, 10.0f, area.getHeight() - 2.0f);

    juce::ColourGradient capGradient (juce::Colour (0xffddd7c9), 0.0f, cap.getY(),
                                      juce::Colour (0xff726d63), 0.0f, cap.getBottom(), false);
    capGradient.addColour (0.36, juce::Colour (0xffbdb7aa));
    g.setGradientFill (capGradient);
    g.fillRoundedRectangle (cap, 2.0f);

    g.setColour (juce::Colour (0xff575349));
    g.drawRoundedRectangle (cap.reduced (0.5f), 2.0f, 1.0f);
}

void ParamSliderH::setFromPosition (float x)
{
    if (parameter == nullptr)
        return;

    const auto area = getLocalBounds().toFloat();
    const auto proportion = juce::jlimit (0.0f, 1.0f, x / juce::jmax (1.0f, area.getWidth()));
    const auto newValue = parameter->getNormalisableRange().convertFrom0to1 (proportion);

    attachment.setValueAsPartOfGesture (newValue);
}

void ParamSliderH::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMidiLearnMenu (*this, midiLearn, parameterID);
        return;
    }

    attachment.beginGesture();
    setFromPosition (event.position.x);
}

void ParamSliderH::mouseDrag (const juce::MouseEvent& event)
{
    setFromPosition (event.position.x);
}

void ParamSliderH::mouseUp (const juce::MouseEvent&)
{
    attachment.endGesture();
}

ParamStepper::ParamStepper (juce::AudioProcessorValueTreeState& state, const juce::String& parameterIDToUse,
                            MidiLearnManager& midiLearnToUse, bool showOmniWhenZero,
                            bool showNoteNames)
    : parameter (parameterFor (state, parameterIDToUse)),
      attachment (*parameter,
                  [this] (float newValue)
                  {
                      value = newValue;
                      repaint();
                  }),
      midiLearn (midiLearnToUse),
      parameterID (parameterIDToUse),
      omniAtZero (showOmniWhenZero),
      noteNames (showNoteNames)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ParamStepper::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();

    g.setColour (juce::Colour (0xff8e8a80));
    g.drawRoundedRectangle (area.reduced (0.5f), 2.0f, 1.0f);

    juce::ColourGradient body (juce::Colour (0xffded9ce), 0.0f, area.getY(),
                               juce::Colour (0xffc6c1b5), 0.0f, area.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (area.reduced (0.5f), 2.0f);

    g.setColour (juce::Colour (0xff5a5c5e));
    g.setFont (type55::ui::font (14.0f, true));
    g.drawText ("-", area.withWidth (16.0f), juce::Justification::centred, false);
    g.drawText ("+", area.withTrimmedLeft (area.getWidth() - 16.0f),
                juce::Justification::centred, false);

    juce::String text;

    static const char* noteNamesArray[] = { "C", "C#", "D", "D#", "E", "F",
                                             "F#", "G", "G#", "A", "A#", "B" };

    if (noteNames)
        text = noteNamesArray[juce::jlimit (0, 11, juce::roundToInt (value))];
    else if (omniAtZero && value < 0.5f)
        text = "OMNI";
    else if (parameter != nullptr)
        text = parameter->getText (parameter->convertTo0to1 (value), 8);
    else
        text = juce::String ((int) value);

    const auto valueArea = area.reduced (16.0f, 0.0f);
    g.setColour (juce::Colour (0xff2f3134));
    g.setFont (type55::ui::fittedFont (type55::ui::font (13.5f, true), text,
                                       valueArea.getWidth() - 4.0f));
    g.drawText (text, valueArea, juce::Justification::centred, false);
}

void ParamStepper::nudge (int direction)
{
    if (parameter == nullptr)
        return;

    const auto range = parameter->getNormalisableRange();
    const auto interval = range.interval > 0.0f ? range.interval : 1.0f;
    const auto newValue = juce::jlimit (range.start, range.end, value + (float) direction * interval);

    attachment.setValueAsCompleteGesture (newValue);
}

void ParamStepper::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMidiLearnMenu (*this, midiLearn, parameterID);
        return;
    }

    nudge (event.position.x < (float) getWidth() * 0.5f ? -1 : 1);
}
