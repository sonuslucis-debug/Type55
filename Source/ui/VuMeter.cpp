#include "VuMeter.h"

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
}

VuMeter::VuMeter (juce::String channelLabel, std::function<float()> levelProvider)
    : label (std::move (channelLabel)),
      getLevel (std::move (levelProvider))
{
    setOpaque (false);
    startTimerHz (30);
}

VuMeter::~VuMeter() = default;

float VuMeter::valueForLevel (float rms)
{
    if (rms <= 1.0e-5f)
        return 0.0f;

    // 0 VU is calibrated at 0.25 RMS.
    const auto db = 20.0f * std::log10 (rms / 0.25f);
    return juce::jlimit (0.0f, 1.0f, (db - minDb) / (maxDb - minDb));
}

float VuMeter::angleForValue (float value)
{
    return -sweepDegrees + 2.0f * sweepDegrees * juce::jlimit (0.0f, 1.0f, value);
}

void VuMeter::timerCallback()
{
    const auto target = valueForLevel (getLevel ? getLevel() : 0.0f);

    // ~10 ms attack, ~300 ms release at 30 Hz.
    const auto coefficient = target > displayed ? 0.96f : 0.11f;
    displayed += (target - displayed) * coefficient;

    if (std::abs (target - displayed) > 0.0005f)
        repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    const auto bezel = juce::Rectangle<float> (1.0f, 1.0f, 204.0f, 86.0f);
    const auto face  = juce::Rectangle<float> (5.0f, 5.0f, 196.0f, 78.0f);

    // Bezel
    g.setColour (juce::Colour (0xff1b1c1e));
    g.fillRoundedRectangle (bezel, 4.0f);

    g.setColour (juce::Colour (0xff414346));
    g.drawRoundedRectangle (bezel.reduced (1.0f), 3.0f, 1.0f);

    // Face
    juce::ColourGradient backlight (juce::Colour (0xfffffdf2), face.getCentreX(),
                                    face.getY() + face.getHeight() * 0.62f,
                                    juce::Colour (0xffdccdb0), face.getX(),
                                    face.getBottom(), true);
    backlight.addColour (0.45, juce::Colour (0xfff9f1dd));
    backlight.addColour (0.8, juce::Colour (0xffecdfc4));

    g.setGradientFill (backlight);
    g.fillRoundedRectangle (face, 2.0f);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());

    // Scale arc
    juce::Path arc;
    arc.addCentredArc (pivotX, pivotY, scaleRadius, scaleRadius, 0.0f,
                       juce::degreesToRadians (angleForValue (0.0f)),
                       juce::degreesToRadians (angleForValue (1.0f)), true);
    g.setColour (Palette::meterInk);
    g.strokePath (arc, juce::PathStrokeType (1.2f));

    // Red zone 0 .. +3
    juce::Path redZone;
    const auto zeroValue = (0.0f - minDb) / (maxDb - minDb);
    redZone.addCentredArc (pivotX, pivotY, scaleRadius, scaleRadius, 0.0f,
                           juce::degreesToRadians (angleForValue (zeroValue)),
                           juce::degreesToRadians (angleForValue (1.0f)), true);
    g.setColour (Palette::meterRed);
    g.strokePath (redZone, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    // Ticks and labels
    static const float ticks[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f,
                                   0.0f, 1.0f, 2.0f, 3.0f };
    static const float labelled[] = { -20.0f, -10.0f, -5.0f, 0.0f, 3.0f };

    g.setFont (type55::ui::font (6.6f, true));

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
        g.setFont (type55::ui::font (7.0f, true));
        g.drawText (text,
                    juce::Rectangle<float> (position.x - 14.0f, position.y - 5.0f, 28.0f, 10.0f),
                    juce::Justification::centred, false);
    }

    // VU legend
    g.setColour (Palette::meterInk.withAlpha (0.55f));
    g.setFont (type55::ui::font (8.0f, true));
    g.drawText ("VU", juce::Rectangle<float> (pivotX - 20.0f, 66.0f, 40.0f, 10.0f),
                juce::Justification::centred, false);

    // Needle
    const auto needleAngle = angleForValue (displayed);
    const auto tip = pointOnDial (needleAngle, scaleRadius - 4.0f);

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawLine (pivotX + 0.8f, pivotY + 0.8f, tip.x + 0.8f, tip.y + 0.8f, 1.8f);

    g.setColour (juce::Colour (0xff221f19));
    g.drawLine (pivotX, pivotY, tip.x, tip.y, 1.3f);

    g.restoreState();

    // Channel label
    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (7.0f, true));
    g.drawText (label, juce::Rectangle<float> (0.0f, faceHeight + 3.0f, widgetWidth, 10.0f),
                juce::Justification::centred, false);
}
