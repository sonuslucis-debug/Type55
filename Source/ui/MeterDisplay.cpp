#include "MeterDisplay.h"

#include "../PluginProcessor.h"
#include "Fonts.h"
#include "Palette.h"

#include <cmath>

namespace
{
    constexpr float widgetWidth = 206.0f;
    constexpr float faceHeight = 88.0f;
    constexpr float pivotX = 103.0f;
    constexpr float pivotY = 140.0f;
    constexpr float scaleRadius = 118.0f;
    constexpr float sweepDegrees = 41.0f;
    constexpr float minDb = -20.0f;
    constexpr float maxDb = 3.0f;

    juce::Point<float> pointOnDial (float angleDegrees, float radius)
    {
        const auto radians = juce::degreesToRadians (angleDegrees);

        return { pivotX + std::sin (radians) * radius,
                 pivotY - std::cos (radians) * radius };
    }

    int tapForMode (MeterDisplay::Mode mode)
    {
        switch (mode)
        {
            case MeterDisplay::Mode::vco1: return 0;
            case MeterDisplay::Mode::vco2: return 1;
            case MeterDisplay::Mode::vcf1: return 2;
            case MeterDisplay::Mode::vcf2: return 3;
            case MeterDisplay::Mode::vca1: return 4;
            case MeterDisplay::Mode::vca2: return 5;
            case MeterDisplay::Mode::vu:
            default:                       return 0;
        }
    }
}

MeterDisplay::MeterDisplay (Type55AudioProcessor& processorToUse, int meterNumber, Mode initialMode)
    : processor (processorToUse),
      channel (juce::jlimit (1, 2, meterNumber)),
      mode (initialMode)
{
    setOpaque (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (30);
}

MeterDisplay::~MeterDisplay() = default;

void MeterDisplay::setMode (Mode newMode)
{
    mode = newMode;
    repaint();
}

float MeterDisplay::valueForLevel (float rms)
{
    if (rms <= 1.0e-5f)
        return 0.0f;

    const auto db = 20.0f * std::log10 (rms / 0.25f);
    return juce::jlimit (0.0f, 1.0f, (db - minDb) / (maxDb - minDb));
}

float MeterDisplay::angleForValue (float value)
{
    return -sweepDegrees + 2.0f * sweepDegrees * juce::jlimit (0.0f, 1.0f, value);
}

juce::String MeterDisplay::labelFor (Mode modeToDescribe)
{
    switch (modeToDescribe)
    {
        case Mode::vco1: return "VCO 1";
        case Mode::vco2: return "VCO 2";
        case Mode::vcf1: return "VCF 1";
        case Mode::vcf2: return "VCF 2";
        case Mode::vca1: return "VCA 1";
        case Mode::vca2: return "VCA 2";
        case Mode::vu:
        default:         return {};
    }
}

void MeterDisplay::timerCallback()
{
    if (mode == Mode::vu)
    {
        const auto target = valueForLevel (processor.getMeterLevel (channel - 1));

        // ~10 ms attack, ~300 ms release at 30 Hz.
        const auto coefficient = target > displayed ? 0.96f : 0.11f;
        displayed += (target - displayed) * coefficient;

        if (std::abs (target - displayed) > 0.0005f)
            repaint();
    }
    else
    {
        processor.readScope (tapForMode (mode), samples.data(), (int) samples.size());
        repaint();
    }
}

void MeterDisplay::mouseDown (const juce::MouseEvent&)
{
    switch (mode)
    {
        case Mode::vu:   mode = Mode::vco1; break;
        case Mode::vco1: mode = Mode::vco2; break;
        case Mode::vco2: mode = Mode::vcf1; break;
        case Mode::vcf1: mode = Mode::vcf2; break;
        case Mode::vcf2: mode = Mode::vca1; break;
        case Mode::vca1: mode = Mode::vca2; break;
        case Mode::vca2: mode = Mode::vu;   break;
    }

    displayed = 0.0f;
    repaint();
}

void MeterDisplay::paint (juce::Graphics& g)
{
    drawFace (g);
    drawLabel (g);

    g.saveState();
    g.reduceClipRegion (juce::Rectangle<float> (5.0f, 5.0f, 196.0f, 78.0f).toNearestInt());

    if (mode == Mode::vu)
        drawDial (g);
    else
        drawScope (g);

    g.restoreState();
}

void MeterDisplay::drawFace (juce::Graphics& g)
{
    const auto bezel = juce::Rectangle<float> (1.0f, 1.0f, 204.0f, 86.0f);
    const auto face  = juce::Rectangle<float> (5.0f, 5.0f, 196.0f, 78.0f);

    g.setColour (juce::Colour (0xff1b1c1e));
    g.fillRoundedRectangle (bezel, 4.0f);

    g.setColour (juce::Colour (0xff414346));
    g.drawRoundedRectangle (bezel.reduced (1.0f), 3.0f, 1.0f);

    juce::ColourGradient backlight (juce::Colour (0xfffffdf2), face.getCentreX(),
                                    face.getY() + face.getHeight() * 0.62f,
                                    juce::Colour (0xffdccdb0), face.getX(),
                                    face.getBottom(), true);
    backlight.addColour (0.45, juce::Colour (0xfff9f1dd));
    backlight.addColour (0.8, juce::Colour (0xffecdfc4));

    g.setGradientFill (backlight);
    g.fillRoundedRectangle (face, 2.0f);
}

void MeterDisplay::drawLabel (juce::Graphics& g)
{
    const auto text = mode == Mode::vu ? "CHANNEL " + juce::String (channel)
                                       : labelFor (mode);

    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (7.6f, true));
    g.drawText (text, juce::Rectangle<float> (0.0f, faceHeight + 3.0f, widgetWidth, 10.0f),
                juce::Justification::centred, false);
}

void MeterDisplay::drawDial (juce::Graphics& g)
{
    juce::Path arc;
    arc.addCentredArc (pivotX, pivotY, scaleRadius, scaleRadius, 0.0f,
                       juce::degreesToRadians (angleForValue (0.0f)),
                       juce::degreesToRadians (angleForValue (1.0f)), true);
    g.setColour (Palette::meterInk);
    g.strokePath (arc, juce::PathStrokeType (1.2f));

    const auto zeroValue = (0.0f - minDb) / (maxDb - minDb);
    juce::Path redZone;
    redZone.addCentredArc (pivotX, pivotY, scaleRadius, scaleRadius, 0.0f,
                           juce::degreesToRadians (angleForValue (zeroValue)),
                           juce::degreesToRadians (angleForValue (1.0f)), true);
    g.setColour (Palette::meterRed);
    g.strokePath (redZone, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    static const float ticks[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f,
                                   0.0f, 1.0f, 2.0f, 3.0f };
    static const float labelled[] = { -20.0f, -10.0f, -5.0f, 0.0f, 3.0f };

    for (const auto tick : ticks)
    {
        const auto value = (tick - minDb) / (maxDb - minDb);
        const auto angle = angleForValue (value);
        const auto inner = pointOnDial (angle, scaleRadius - 7.0f);
        const auto outer = pointOnDial (angle, scaleRadius - 1.0f);

        g.setColour (Palette::meterInk.withAlpha (tick >= 0.0f ? 0.9f : 0.8f));
        g.drawLine (inner.x, inner.y, outer.x, outer.y, tick >= 0.0f ? 1.4f : 1.0f);
    }

    for (const auto tick : labelled)
    {
        const auto value = (tick - minDb) / (maxDb - minDb);
        const auto position = pointOnDial (angleForValue (value), scaleRadius - 30.0f);
        const auto text = tick > 0.0f ? "+" + juce::String ((int) tick)
                                      : juce::String ((int) tick);

        g.setColour (Palette::meterInk.withAlpha (0.9f));
        g.setFont (type55::ui::font (7.6f, true));
        g.drawText (text,
                    juce::Rectangle<float> (position.x - 14.0f, position.y - 5.0f, 28.0f, 10.0f),
                    juce::Justification::centred, false);
    }

    g.setColour (Palette::meterInk.withAlpha (0.55f));
    g.setFont (type55::ui::font (8.0f, true));
    g.drawText ("VU", juce::Rectangle<float> (pivotX - 20.0f, 66.0f, 40.0f, 10.0f),
                juce::Justification::centred, false);

    const auto needleAngle = angleForValue (displayed);
    const auto tip = pointOnDial (needleAngle, scaleRadius - 4.0f);

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawLine (pivotX + 0.8f, pivotY + 0.8f, tip.x + 0.8f, tip.y + 0.8f, 1.8f);

    g.setColour (juce::Colour (0xff221f19));
    g.drawLine (pivotX, pivotY, tip.x, tip.y, 1.3f);
}

void MeterDisplay::drawScope (juce::Graphics& g)
{
    const juce::Rectangle<float> face (5.0f, 5.0f, 196.0f, 78.0f);
    const auto centreY = face.getCentreY();

    // Graticule
    g.setColour (Palette::meterInk.withAlpha (0.12f));

    for (int i = 1; i < 4; ++i)
    {
        const auto x = face.getX() + face.getWidth() * (float) i / 4.0f;
        g.drawVerticalLine ((int) x, face.getY(), face.getBottom());
    }

    g.drawHorizontalLine ((int) centreY, face.getX(), face.getRight());

    g.setColour (Palette::meterInk.withAlpha (0.08f));

    for (int i = 1; i < 4; ++i)
        if (i != 2)
            g.drawHorizontalLine ((int) (face.getY() + face.getHeight() * (float) i / 4.0f),
                                  face.getX(), face.getRight());

    // Trigger on a rising zero crossing so the trace stands still, then show two periods.
    const auto count = (int) samples.size();
    int start = -1;
    int next = -1;

    for (int i = 1; i < count; ++i)
    {
        if (samples[(size_t) i - 1] <= 0.0f && samples[(size_t) i] > 0.0f)
        {
            if (start < 0)
                start = i;
            else
            {
                next = i;
                break;
            }
        }
    }

    if (start < 0)
        start = 0;

    int length = count - start;

    if (next > start)
        length = juce::jmin (count - start, (next - start) * 2);

    length = juce::jlimit (32, count - start, length);

    const auto gain = 1.0f;
    const auto halfHeight = face.getHeight() * 0.42f;

    juce::Path trace;

    for (int i = 0; i < length; ++i)
    {
        const auto x = face.getX() + face.getWidth() * (float) i / (float) (length - 1);
        const auto value = juce::jlimit (-1.4f, 1.4f, samples[(size_t) (start + i)] * gain);
        const auto y = centreY - value * halfHeight;

        if (i == 0)
            trace.startNewSubPath (x, y);
        else
            trace.lineTo (x, y);
    }

    g.setColour (juce::Colour (0xff1c1c1a).withAlpha (0.25f));
    g.strokePath (trace, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff23231f));
    g.strokePath (trace, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}