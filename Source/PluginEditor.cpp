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
      processorRef (p)
{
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

void Type55AudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto scale = (float) getWidth() / (float) PanelMetrics::canvasWidth;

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
    const auto faceX = PanelMetrics::chassisBorder;
    const auto faceW = (float) PanelMetrics::canvasWidth - PanelMetrics::chassisBorder * 2.0f;

    auto keybed = juce::Rectangle<float> (faceX,
                                          (float) PanelMetrics::chassisBorder
                                              + PanelMetrics::keybedY,
                                          faceW,
                                          PanelMetrics::keybedHeight);

    juce::ColourGradient shell (juce::Colour (0xff202124), 0.0f, keybed.getY(),
                                juce::Colour (0xff161719), 0.0f, keybed.getBottom(), false);
    g.setGradientFill (shell);
    g.fillRect (keybed);

    g.setColour (juce::Colour (0xff8d887e));
    g.drawHorizontalLine ((int) keybed.getY(), keybed.getX(), keybed.getRight());

    auto keyArea = keybed.reduced (16.0f, 22.0f);

    g.setColour (juce::Colour (0xff6e2c27));
    g.fillRect (keyArea.withHeight (4.0f));

    g.setColour (juce::Colour (0xff2a2b2e));
    g.fillRoundedRectangle (keyArea.withTrimmedTop (4.0f), 3.0f);
}
