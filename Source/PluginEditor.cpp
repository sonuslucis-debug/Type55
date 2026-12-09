#include "PluginEditor.h"
#include "PluginProcessor.h"

#include "BinaryData.h"

namespace
{
    juce::Typeface::Ptr montserratTypeface()
    {
        static juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor (
            BinaryData::Montserrat_ttf, BinaryData::Montserrat_ttfSize);

        return typeface;
    }

    float textWidth (const juce::Font& font, const juce::String& text)
    {
        juce::GlyphArrangement arrangement;
        arrangement.addLineOfText (font, text, 0.0f, 0.0f);

        return arrangement.getBoundingBox (0, -1, true).getWidth();
    }
}

juce::Font Type55AudioProcessorEditor::uiFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions (montserratTypeface())
                           .withHeight (height)
                           .withStyle (bold ? "Bold" : "Regular"));
}

Type55AudioProcessorEditor::Type55AudioProcessorEditor (Type55AudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      keyboard (p.getKeyboardState())
{
    addAndMakeVisible (keyboard);

    setResizable (true, true);

    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) PanelMetrics::canvasWidth
                                / (double) PanelMetrics::canvasHeight);

    setResizeLimits (juce::roundToInt (PanelMetrics::canvasWidth  * PanelMetrics::minScale),
                     juce::roundToInt (PanelMetrics::canvasHeight * PanelMetrics::minScale),
                     juce::roundToInt (PanelMetrics::canvasWidth  * PanelMetrics::maxScale),
                     juce::roundToInt (PanelMetrics::canvasHeight * PanelMetrics::maxScale));

    setSize (juce::roundToInt (PanelMetrics::canvasWidth  * PanelMetrics::defaultScale),
             juce::roundToInt (PanelMetrics::canvasHeight * PanelMetrics::defaultScale));
}

float Type55AudioProcessorEditor::designScale() const
{
    return (float) getWidth() / (float) PanelMetrics::canvasWidth;
}

juce::Rectangle<float> Type55AudioProcessorEditor::keybedArea() const
{
    return { PanelMetrics::chassisBorder,
             PanelMetrics::chassisBorder + PanelMetrics::keybedY,
             (float) PanelMetrics::canvasWidth - PanelMetrics::chassisBorder * 2.0f,
             PanelMetrics::keybedHeight };
}

juce::Rectangle<float> Type55AudioProcessorEditor::keysArea() const
{
    auto inner = keybedArea().reduced (PanelMetrics::keybedPadX, PanelMetrics::keybedPadY);

    inner.removeFromLeft (PanelMetrics::wheelsWidth + PanelMetrics::keybedGap);

    return inner;
}

juce::Rectangle<float> Type55AudioProcessorEditor::wheelArea (int which) const
{
    auto inner = keybedArea().reduced (PanelMetrics::keybedPadX, PanelMetrics::keybedPadY);

    const auto block = inner.removeFromLeft (PanelMetrics::wheelsWidth);
    const auto slotsWidth = PanelMetrics::wheelSlotW * 2.0f + PanelMetrics::wheelGap;
    const auto left = block.getX() + (block.getWidth() - slotsWidth) * 0.5f;

    juce::Rectangle<float> slot (left + (which == 1 ? 0.0f : PanelMetrics::wheelSlotW + PanelMetrics::wheelGap),
                                 block.getY() + (block.getHeight() - PanelMetrics::wheelSlotH) * 0.5f,
                                 PanelMetrics::wheelSlotW,
                                 PanelMetrics::wheelSlotH);

    return slot.withSizeKeepingCentre (PanelMetrics::wheelBodyW, PanelMetrics::wheelBodyH);
}

void Type55AudioProcessorEditor::resized()
{
    const auto scale = designScale();

    keyboard.setBounds (keysArea().transformedBy (juce::AffineTransform::scale (scale))
                            .toNearestInt());
}

void Type55AudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto scale = designScale();

    g.saveState();
    g.addTransform (juce::AffineTransform::scale (scale));
    g.fillAll (Palette::chassisBlack);

    paintChassis (g);
    paintFaceplate (g);

    g.restoreState();
}

void Type55AudioProcessorEditor::paintChassis (juce::Graphics& g)
{
    juce::Rectangle<float> chassis (0.0f, 0.0f,
                                    (float) PanelMetrics::canvasWidth,
                                    (float) PanelMetrics::canvasHeight);

    g.setColour (Palette::chassis);
    g.fillRoundedRectangle (chassis, PanelMetrics::chassisCorner);

    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.08f), 0.0f, 0.0f,
                                juce::Colours::transparentWhite, 0.0f, 24.0f, false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (chassis.reduced (1.0f), PanelMetrics::chassisCorner);
}

void Type55AudioProcessorEditor::paintFaceplate (juce::Graphics& g)
{
    auto face = juce::Rectangle<float> (0.0f, 0.0f,
                                        (float) PanelMetrics::canvasWidth,
                                        (float) PanelMetrics::canvasHeight)
                    .reduced (PanelMetrics::chassisBorder);

    juce::ColourGradient faceGradient (Palette::faceTop,    face.getCentreX(), face.getY(),
                                       Palette::faceBottom, face.getCentreX(), face.getBottom(),
                                       false);
    faceGradient.addColour (0.42, Palette::faceMid);

    g.setGradientFill (faceGradient);
    g.fillRoundedRectangle (face, PanelMetrics::faceCorner);

    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawHorizontalLine ((int) face.getY(), face.getX() + 1.0f, face.getRight() - 1.0f);

    paintHeader (g);
    paintKeybed (g);
    paintWheels (g);
}

void Type55AudioProcessorEditor::paintHeader (juce::Graphics& g)
{
    const auto faceX = PanelMetrics::chassisBorder;
    const auto faceW = (float) PanelMetrics::canvasWidth - PanelMetrics::chassisBorder * 2.0f;
    const auto headerBottom = (float) PanelMetrics::chassisBorder + PanelMetrics::headerHeight;

    g.setColour (Palette::line);
    g.drawHorizontalLine ((int) headerBottom, faceX, faceX + faceW);
    g.setColour (juce::Colours::white.withAlpha (0.62f));
    g.drawHorizontalLine ((int) headerBottom + 1, faceX, faceX + faceW);

    const auto left = faceX + PanelMetrics::headerPadding;
    const auto brandTop = (float) PanelMetrics::chassisBorder + 34.0f;

    g.setColour (Palette::legendMuted);
    g.setFont (uiFont (8.0f, true));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("STUDIO INSTRUMENT \xc2\xb7 1978")),
                juce::Rectangle<float> (left, brandTop, 400.0f, 12.0f),
                juce::Justification::centredLeft, false);

    const auto wordTop = brandTop + 20.0f;
    const auto wordFont = uiFont (49.0f);
    const auto typeWidth = textWidth (wordFont, "TYPE");

    g.setColour (Palette::ink);
    g.setFont (wordFont);
    g.drawText ("TYPE", juce::Rectangle<float> (left, wordTop, 220.0f, 52.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::ink.withAlpha (0.92f));
    g.drawText ("55",
                juce::Rectangle<float> (left + typeWidth + 0.30f * 49.0f, wordTop, 90.0f, 52.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::sub);
    g.setFont (uiFont (8.5f));
    g.drawText ("TWO-CHANNEL ANALOGUE SYNTHESIZER",
                juce::Rectangle<float> (left, wordTop + 60.0f, 400.0f, 12.0f),
                juce::Justification::centredLeft, false);
}

void Type55AudioProcessorEditor::paintKeybed (juce::Graphics& g)
{
    const auto keybed = keybedArea();

    juce::ColourGradient shell (juce::Colour (0xff202124), 0.0f, keybed.getY(),
                                juce::Colour (0xff161719), 0.0f, keybed.getBottom(), false);
    g.setGradientFill (shell);
    g.fillRect (keybed);

    g.setColour (juce::Colour (0xff8d887e));
    g.drawHorizontalLine ((int) keybed.getY(), keybed.getX(), keybed.getRight());

    const auto inner = keybed.reduced (PanelMetrics::keybedPadX, PanelMetrics::keybedPadY);

    g.setColour (juce::Colour (0xff6e2c27));
    g.fillRect (inner.withHeight (4.0f));

    g.setColour (juce::Colour (0xff222327));
    g.fillRoundedRectangle (inner.withTrimmedTop (4.0f), 3.0f);
}

void Type55AudioProcessorEditor::paintWheels (juce::Graphics& g)
{
    juce::Rectangle<float> slots[3];

    for (int which = 1; which <= 2; ++which)
    {
        const auto wheel = wheelArea (which);
        const auto slot = wheel.expanded (4.0f, 9.0f);
        slots[which] = slot;

        // Recessed slot
        juce::ColourGradient slotGradient (juce::Colour (0xff2c2d30), 0.0f, slot.getY(),
                                           juce::Colour (0xff141516), 0.0f, slot.getBottom(),
                                           false);
        g.setGradientFill (slotGradient);
        g.fillRoundedRectangle (slot, 3.0f);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (slot.reduced (0.5f), 3.0f, 1.0f);

        // Wheel body
        juce::ColourGradient body (juce::Colour (0xff4a4c50), 0.0f, wheel.getY(),
                                   juce::Colour (0xff26282b), 0.0f, wheel.getBottom(), false);
        g.setGradientFill (body);
        g.fillRoundedRectangle (wheel, 4.0f);

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (wheel.reduced (1.0f), 4.0f, 1.0f);

        // Ridges
        g.setColour (juce::Colours::black.withAlpha (0.25f));

        for (float y = wheel.getY() + 6.0f; y < wheel.getBottom() - 4.0f; y += 6.0f)
            g.drawHorizontalLine ((int) y, wheel.getX() + 3.0f, wheel.getRight() - 3.0f);

        // Position marker
        const auto value = which == 1 ? pitchValue : modValue;
        const auto travel = wheel.getHeight() * 0.5f - 8.0f;
        const auto centre = wheel.getCentreY();
        const auto markerY = which == 1 ? centre - value * travel
                                        : wheel.getBottom() - 8.0f - value * (wheel.getHeight() - 16.0f);

        g.setColour (Palette::knobPointer.withAlpha (0.9f));
        g.fillRoundedRectangle (wheel.getX() + 2.0f, markerY - 1.0f,
                                wheel.getWidth() - 4.0f, 2.0f, 1.0f);
    }

    // Labels sit under the slots, inside the keybed band.
    g.setColour (Palette::legendMuted);
    g.setFont (uiFont (6.5f, true));

    g.drawText ("PITCH", slots[1].withTop (slots[1].getBottom() + 2.0f).withHeight (10.0f),
                juce::Justification::centred, false);
    g.drawText ("MOD", slots[2].withTop (slots[2].getBottom() + 2.0f).withHeight (10.0f),
                juce::Justification::centred, false);
}

void Type55AudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.position / designScale();

    for (int which = 1; which <= 2; ++which)
    {
        if (wheelArea (which).expanded (6.0f, 10.0f).contains (position))
        {
            draggingWheel = which;
            dragStartValue = which == 1 ? pitchValue : modValue;
            dragStartY = position.y;
            return;
        }
    }
}

void Type55AudioProcessorEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingWheel == 0)
        return;

    const auto position = event.position / designScale();
    const auto delta = (dragStartY - position.y) / 100.0f;

    if (draggingWheel == 1)
    {
        pitchValue = juce::jlimit (-1.0f, 1.0f, dragStartValue + delta);
        processorRef.setPitchWheel (pitchValue);
    }
    else
    {
        modValue = juce::jlimit (0.0f, 1.0f, dragStartValue + delta);
        processorRef.setModWheel (modValue);
    }

    repaint();
}

void Type55AudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    if (draggingWheel == 1)
    {
        pitchValue = 0.0f;
        processorRef.setPitchWheel (0.0f);
        repaint();
    }

    draggingWheel = 0;
}
