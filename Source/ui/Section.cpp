#include "Section.h"

#include "Controls.h"
#include "Fonts.h"
#include "Palette.h"

namespace
{
    constexpr float headerHeight = 40.0f;
    constexpr float padX = 9.0f;
    constexpr float slotHeight = 58.0f;
    constexpr float faderHeight = 150.0f;
    constexpr float labelGap = 5.0f;
    constexpr float labelHeight = 24.0f;
    constexpr float tierGap = 10.0f;
    constexpr float faderColumnGap = 8.0f;

    float tierTop (int tier)
    {
        return tier <= 1 ? headerHeight
                         : headerHeight + slotHeight + labelGap + labelHeight + tierGap;
    }
}

Section::Section (juce::AudioProcessorValueTreeState& stateToUse,
                  Type55LookAndFeel& lookAndFeelToUse,
                  MidiLearnManager& midiLearnToUse,
                  int sectionNumber,
                  const juce::String& sectionTitle,
                  juce::Colour accentColour,
                  juce::Colour washTop,
                  juce::Colour washMid,
                  int gridColumns,
                  float faderColumnWidth)
    : state (stateToUse),
      lookAndFeel (lookAndFeelToUse),
      midiLearn (midiLearnToUse),
      number (sectionNumber),
      title (sectionTitle),
      accent (accentColour),
      washStart (washTop),
      washEnd (washMid),
      columns (juce::jmax (1, gridColumns)),
      faderWidth (faderColumnWidth)
{
    setInterceptsMouseClicks (false, true);
}

void Section::addKnob (int col, int tier, const juce::String& parameterID, const juce::String& label,
                       bool extendedControl)
{
    auto* knob = new ParamKnob (state, parameterID, midiLearn);
    knob->setLookAndFeel (&lookAndFeel);
    components.add (knob);
    addAndMakeVisible (knob);

    items.push_back ({ Kind::knob, col, tier, knob, { label }, {}, {}, 0.0f, extendedControl });
    resized();
}

void Section::addFader (int col, const juce::String& parameterID, const juce::StringArray& label,
                        bool extendedControl)
{
    auto* fader = new ParamFader (state, parameterID, midiLearn);
    fader->setLookAndFeel (&lookAndFeel);
    components.add (fader);
    addAndMakeVisible (fader);

    items.push_back ({ Kind::fader, col, 1, fader, label, {}, {}, 0.0f, extendedControl });
    resized();
}

void Section::addChoice (int col, int tier, const juce::String& parameterID,
                         const juce::StringArray& choices, const juce::StringArray& label,
                         bool extendedControl)
{
    auto* choice = new ParamChoice (state, parameterID, choices, midiLearn);
    components.add (choice);
    addAndMakeVisible (choice);

    items.push_back ({ Kind::choice, col, tier, choice, label, {}, {}, 0.0f, extendedControl });
    resized();
}

void Section::addToggle (int col, int tier, const juce::String& parameterID, const juce::String& label,
                         bool extendedControl, const juce::String& offLabel)
{
    auto* toggle = new ParamToggle (state, parameterID, midiLearn, 1.0f, [this] { repaint(); });
    components.add (toggle);
    addAndMakeVisible (toggle);

    items.push_back ({ Kind::toggle, col, tier, toggle, { label }, offLabel, {}, 0.0f, extendedControl });
    resized();
}

void Section::setControlXOffset (int col, int tier, float offset)
{
    for (auto& item : items)
    {
        if (item.col == col && item.tier == tier)
        {
            item.xOffset = offset;
            resized();
            repaint();
            return;
        }
    }
}

void Section::setExtendedControlsEnabled (bool enabled)
{
    for (auto& item : items)
    {
        if (! item.extended || item.component == nullptr)
            continue;

        item.component->setAlpha (enabled ? 1.0f : 0.45f);
        item.component->setInterceptsMouseClicks (enabled, enabled);
    }

    repaint();
}

void Section::resized()
{
    const auto contentWidth = (float) getWidth() - padX * 2.0f;
    const auto reserve = faderWidth > 0.0f ? faderWidth + faderColumnGap : 0.0f;
    const auto cellWidth = (contentWidth - reserve) / (float) columns;

    for (auto& item : items)
    {
        const auto cellX = padX + cellWidth * (float) item.col + item.xOffset;
        const auto top = tierTop (item.tier);

        switch (item.kind)
        {
            case Kind::knob:
            {
                const auto size = juce::jmin (58.0f, cellWidth - 4.0f);
                item.component->setBounds (juce::Rectangle<float> (size, size)
                                               .withCentre ({ cellX + cellWidth * 0.5f,
                                                              top + slotHeight * 0.5f })
                                               .toNearestInt());
                item.labelBounds = juce::Rectangle<float> (cellX, top + slotHeight + labelGap,
                                                           cellWidth, labelHeight)
                                       .toNearestInt();
                break;
            }

            case Kind::fader:
            {
                const auto width = juce::jmin (38.0f, cellWidth - 2.0f);
                const auto faderCentreX = faderWidth > 0.0f
                                              ? padX + cellWidth * (float) columns + faderColumnGap
                                                    + faderWidth * 0.5f
                                              : cellX + cellWidth * 0.5f;

                item.component->setBounds (juce::Rectangle<float> (width, faderHeight)
                                               .withCentre ({ faderCentreX,
                                                              headerHeight + faderHeight * 0.5f })
                                               .toNearestInt());

                const auto labelWidth = faderWidth > 0.0f ? faderWidth : cellWidth;
                const auto labelX = faderWidth > 0.0f ? faderCentreX - faderWidth * 0.5f : cellX;

                item.labelBounds = juce::Rectangle<float> (labelX,
                                                           headerHeight + faderHeight + labelGap,
                                                           labelWidth,
                                                           labelHeight * 2.0f)
                                       .toNearestInt();
                break;
            }

            case Kind::choice:
            {
                item.component->setBounds (juce::Rectangle<float> (cellWidth - 8.0f, 26.0f)
                                               .withCentre ({ cellX + cellWidth * 0.5f,
                                                              top + 25.0f })
                                               .toNearestInt());
                item.labelBounds = juce::Rectangle<float> (cellX, top + slotHeight + labelGap,
                                                           cellWidth, labelHeight)
                                       .toNearestInt();
                break;
            }

            case Kind::toggle:
            {
                item.component->setBounds (juce::Rectangle<float> (34.0f, 26.0f)
                                               .withCentre ({ cellX + cellWidth * 0.5f,
                                                              top + slotHeight * 0.5f })
                                               .toNearestInt());
                item.labelBounds = juce::Rectangle<float> (cellX, top + slotHeight + labelGap,
                                                           cellWidth, labelHeight)
                                       .toNearestInt();
                break;
            }
        }
    }
}

void Section::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto width = bounds.getWidth();

    // Section wash: accent at the top, fading out near the bottom of the section.
    juce::ColourGradient wash (washStart, 0.0f, 0.0f,
                               washStart.withAlpha (0.0f), 0.0f, bounds.getHeight(), false);
    wash.addColour (0.58, washEnd);
    wash.addColour (0.96, washStart.withAlpha (0.0f));
    g.setGradientFill (wash);
    g.fillRect (bounds);

    // Accent rule.
    g.setColour (accent.withAlpha (0.58f));
    g.fillRect (0.0f, 0.0f, width, 3.0f);

    // Header: marker, title, number.
    g.setColour (accent.withAlpha (0.9f));
    g.fillRect (padX, 15.0f, 4.0f, 13.0f);

    const auto titleArea = juce::Rectangle<float> (padX + 9.0f, 12.0f,
                                                   width - padX * 3.0f, 20.0f);

    g.setFont (type55::ui::font (13.0f, true));

    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawText (title, titleArea.translated (0.0f, 1.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::title);
    g.drawText (title, titleArea, juce::Justification::centredLeft, false);

    g.setColour (accent);
    g.setFont (type55::ui::font (10.0f, true));
    g.drawText (juce::String (number).paddedLeft ('0', 2),
                juce::Rectangle<float> (width - padX - 40.0f, 13.0f, 40.0f, 18.0f),
                juce::Justification::centredRight, false);

    // Labels: engraved look - light highlight below, dark legend on top.
    for (const auto& item : items)
    {
        if (item.label.isEmpty())
            continue;

        const auto twoLine = item.label.size() > 1;
        const auto labelFont = type55::ui::font (twoLine ? 18.0f : 20.0f, true);

        auto drawLegend = [&] (const juce::String& text, juce::Rectangle<float> area)
        {
            g.setFont (type55::ui::fittedFont (labelFont, text,
                                               juce::jmax (1.0f, area.getWidth() - 4.0f)));

            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.drawText (text, area.translated (0.0f, 1.0f),
                        juce::Justification::centredTop, false);

            g.setColour (juce::Colour (0xff303237));
            g.drawText (text, area, juce::Justification::centredTop, false);
        };

        if (item.kind == Kind::toggle && item.component != nullptr
            && ! static_cast<const ParamToggle*> (item.component)->isOn()
            && item.offLabel.isNotEmpty())
        {
            drawLegend (item.offLabel, item.labelBounds.toFloat());
        }
        else if (! twoLine)
        {
            drawLegend (item.label[0], item.labelBounds.toFloat());
        }
        else
        {
            auto area = item.labelBounds.toFloat();
            const auto lineHeight = area.getHeight() * 0.5f;

            for (int line = 0; line < item.label.size() && line < 2; ++line)
                drawLegend (item.label[line],
                            area.withY (area.getY() + lineHeight * (float) line)
                                .withHeight (lineHeight));
        }
    }

    // Divider: line plus a highlight offset one pixel.
    g.setColour (Palette::line.withAlpha (0.85f));
    g.drawVerticalLine ((int) width - 1, 0.0f, bounds.getHeight());
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawVerticalLine ((int) width, 0.0f, bounds.getHeight());
}
