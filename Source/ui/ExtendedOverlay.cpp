#include "ExtendedOverlay.h"

#include "../PluginProcessor.h"
#include "Fonts.h"
#include "Palette.h"

namespace
{
    constexpr float dialogWidth = 1040.0f;
    constexpr float dialogHeight = 720.0f;
    constexpr float frame = 26.0f;
    constexpr float titleHeight = 54.0f;
    constexpr float tabHeight = 34.0f;
    constexpr float footerHeight = 42.0f;
    constexpr float rowHeight = 34.0f;
    constexpr float headerHeight = 36.0f;
    constexpr float groupGap = 12.0f;

    juce::String utf8 (const char* text)
    {
        return juce::String::fromUTF8 (text);
    }
}

//------------------------------------------------------------------------------------------
OverlayGroup::OverlayGroup (const juce::String& groupTitle, juce::Colour accentColour,
                            const juce::String& stateText)
    : title (groupTitle),
      state (stateText),
      accent (accentColour)
{
}

void OverlayGroup::addRow (const juce::String& label, juce::Component* control, int controlWidth)
{
    controls.add (control);
    addAndMakeVisible (control);
    rows.push_back ({ label, control, controlWidth });
}

void OverlayGroup::setControlsEnabled (bool enabled)
{
    for (auto* control : controls)
    {
        control->setAlpha (enabled ? 1.0f : 0.45f);
        control->setInterceptsMouseClicks (enabled, enabled);
    }
}

int OverlayGroup::getPreferredHeight() const{
    return juce::roundToInt (headerHeight + (float) rows.size() * rowHeight + 6.0f);
}

void OverlayGroup::resized()
{
    const auto width = (float) getWidth();

    for (size_t i = 0; i < rows.size(); ++i)
    {
        auto& row = rows[i];
        const auto y = headerHeight + (float) i * rowHeight;

        row.control->setBounds (juce::roundToInt (width - 10.0f - (float) row.width),
                                juce::roundToInt (y + (rowHeight - 26.0f) * 0.5f),
                                row.width, 26);
    }
}

void OverlayGroup::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient wash (accent.withAlpha (0.10f), 0.0f, bounds.getY(),
                               accent.withAlpha (0.02f), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (wash);
    g.fillRoundedRectangle (bounds, 3.0f);

    g.setColour (juce::Colour (0xff9c978c));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    // Header
    g.setColour (accent.withAlpha (0.9f));
    g.fillRect (10.0f, 9.0f, 3.0f, 10.0f);

    g.setFont (type55::ui::font (13.5f, true));

    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawText (title, juce::Rectangle<float> (17.0f, 6.0f, bounds.getWidth() - 80.0f, 16.0f)
                           .translated (0.0f, 1.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::title);
    g.drawText (title, juce::Rectangle<float> (17.0f, 6.0f, bounds.getWidth() - 80.0f, 16.0f),
                juce::Justification::centredLeft, false);

    if (state.isNotEmpty())
    {
        g.setColour (accent);
        g.setFont (type55::ui::font (12.0f, true));
        g.drawText (state, juce::Rectangle<float> (bounds.getWidth() - 92.0f, 4.0f, 80.0f, 18.0f),
                    juce::Justification::centredRight, false);
    }

    // Row separators and labels
    for (size_t i = 0; i < rows.size(); ++i)
    {
        const auto y = headerHeight + (float) i * rowHeight;

        if (i + 1 < rows.size())
        {
            g.setColour (juce::Colour (0xff000000).withAlpha (0.08f));
            g.drawHorizontalLine ((int) (y + rowHeight), 10.0f, bounds.getWidth() - 10.0f);
        }

        const auto labelArea = juce::Rectangle<float> (10.0f, y + 3.0f,
                                                       bounds.getWidth() - 20.0f - (float) rows[i].width - 10.0f,
                                                       22.0f);

        g.setColour (Palette::legend);
        g.setFont (type55::ui::fittedFont (type55::ui::font (14.0f, true),
                                           rows[i].label, labelArea.getWidth() - 4.0f));
        g.drawText (rows[i].label, labelArea, juce::Justification::centredLeft, false);
    }
}

//------------------------------------------------------------------------------------------
ExtendedOverlay::ExtendedOverlay (Type55AudioProcessor& processorToUse)
    : processorRef (processorToUse)
{
    auto& state = processorToUse.getAPVTS();
    auto& midiLearn = processorToUse.getMidiLearnManager();

    auto addGroup = [this] (const juce::String& name, juce::Colour accent,
                            const juce::String& status)
    {
        auto* group = groups.add (new OverlayGroup (name, accent, status));
        addAndMakeVisible (group);
        return group;
    };

    // Column 1
    {
        auto* voice = addGroup ("VOICE", Palette::accentPerf, "MONO");
        voice->addRow ("NOTE PRIORITY",
                       new ParamChoice (state, "global_notePriority", { "LAST", "LOW", "HIGH" }, midiLearn, 1.35f), 120);
        voice->addRow ("POLY VOICES",
                       new ParamChoice (state, "global_polyVoices", { "2", "4", "8" }, midiLearn, 1.35f), 120);
        voice->addRow ("BEND RANGE", new ParamStepper (state, "global_pitchBendRange", midiLearn), 90);

        auto* performance = addGroup ("PERFORMANCE", Palette::accentPerf, "LIVE");
        performance->addRow (utf8 ("VELOCITY \xe2\x86\x92 VCA"),
                             new ParamSliderH (state, "perf_velocityToVca", midiLearn), 86);        performance->addRow (utf8 ("VELOCITY \xe2\x86\x92 VCF"),
                             new ParamSliderH (state, "perf_velocityToVcf", midiLearn), 86);
        performance->addRow (utf8 ("AFTERTOUCH \xe2\x86\x92 VCF"),
                             new ParamSliderH (state, "perf_aftertouchToVcf", midiLearn), 86);
        performance->addRow (utf8 ("AFTERTOUCH \xe2\x86\x92 LFO"),
                             new ParamSliderH (state, "perf_aftertouchToLfo", midiLearn), 86);
        performance->addRow ("DRIFT", new ParamSliderH (state, "global_drift", midiLearn), 86);
        performance->addRow ("VARIANCE", new ParamSliderH (state, "global_variance", midiLearn), 86);

        auto* tuning = addGroup ("MICROTUNING", Palette::accentLfo, "TUNING");
        tuning->addRow ("SYSTEM",
                        new ParamChoice (state, "global_tuningMode",
                                         { "EQUAL", "JUST", "SCALA" }, midiLearn, 1.35f), 130);
        tuning->addRow ("ROOT",
                        new ParamStepper (state, "global_tuningRoot", midiLearn, false, true), 90);

        auto* scalaKey = new MetalButton ("LOAD SCALA");
        scalaKey->onClick = [this] { chooseScala(); };
        tuning->addRow ("SCALA FILE", scalaKey, 130);
    }

    // Column 2
    {
        auto* osc = addGroup ("OSC / FILTER", Palette::accentVcf, "VCO");
        osc->addRow ("KEY TRACK VCF 1", new ParamSliderH (state, "vcf1_keyTrack", midiLearn), 86);
        osc->addRow ("KEY TRACK VCF 2", new ParamSliderH (state, "vcf2_keyTrack", midiLearn), 86);
        osc->addRow ("FILTER FM", new ParamSliderH (state, "vcf_filterFm", midiLearn), 86);
        osc->addRow ("OSC SYNC", new ParamToggle (state, "osc_sync", midiLearn, 1.3f), 50);
        osc->addRow ("CROSS-MOD", new ParamSliderH (state, "osc_crossMod", midiLearn), 86);
        osc->addRow ("SUB LEVEL", new ParamSliderH (state, "osc_subLevel", midiLearn), 86);

        auto* routing = addGroup ("ROUTING", Palette::accentMixer, "MIXER");
        routing->addRow (utf8 ("NOISE \xe2\x86\x92 VCF 2"),
                         new ParamSliderH (state, "mix_noiseToVcf2", midiLearn), 86);
    }

    // Column 3
    {
        auto* keybed = addGroup ("KEYBED", Palette::accentEg, "C2 - B4");
        keybed->addRow ("OCTAVE SHIFT", new ParamStepper (state, "global_octaveShift", midiLearn), 90);
        keybed->addRow ("TRANSPOSE", new ParamStepper (state, "global_transpose", midiLearn), 96);
        keybed->addRow ("VELOCITY CURVE",
                        new ParamChoice (state, "perf_velocityCurve", { "LIN", "SOFT", "HARD" }, midiLearn, 1.35f), 130);

        auto* quality = addGroup ("QUALITY", Palette::accentVca, "GLOBAL");
        quality->addRow ("OVERSAMPLING",
                         new ParamChoice (state, "global_quality",
                                          { utf8 ("1\xc3\x97"), utf8 ("2\xc3\x97"),
                                            utf8 ("4\xc3\x97"), utf8 ("8\xc3\x97") },
                                          midiLearn, 1.35f), 130);
        quality->addRow ("MIDI CHANNEL",
                         new ParamStepper (state, "global_midiChannel", midiLearn, true), 104);
    }

    addAndMakeVisible (closeKey);
    addAndMakeVisible (footerClose);

    vintageToggle = std::make_unique<ParamToggle> (state, "global_vintageMode", midiLearn, 1.2f);
    addAndMakeVisible (*vintageToggle);

    closeKey.onClick = [this] { close(); };
    footerClose.onClick = [this] { close(); };

    setWantsKeyboardFocus (true);
    setVisible (false);
}

void ExtendedOverlay::setVintageMode (bool vintageOnState)
{
    vintageOn = vintageOnState;

    // PERFORMANCE, MICROTUNING, OSC/FILTER, ROUTING and KEYBED are extended features.
    for (int i = 1; i <= 5; ++i)
        if (auto* group = groups[i])
            group->setControlsEnabled (! vintageOn);

    repaint();
}

juce::Rectangle<float> ExtendedOverlay::dialogBounds() const
{
    auto area = getLocalBounds().toFloat();

    return juce::Rectangle<float> (dialogWidth, dialogHeight)
        .withCentre (area.getCentre());
}

juce::Rectangle<float> ExtendedOverlay::faceBounds() const
{
    return dialogBounds().reduced (frame);
}

void ExtendedOverlay::open()
{
    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
    repaint();
}

void ExtendedOverlay::close()
{
    setVisible (false);
}

void ExtendedOverlay::chooseScala()
{
    scalaChooser = std::make_unique<juce::FileChooser> (
        "Load Scala scale",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
        "*.scl");

    scalaChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (processorRef.getTuningManager().loadScalaFile (file))
                                  {
                                      if (auto* parameter = processorRef.getAPVTS()
                                                                .getParameter ("global_tuningMode"))
                                          parameter->setValueNotifyingHost (1.0f);

                                      repaint();
                                  }
                              });
}

bool ExtendedOverlay::keyPressed (const juce::KeyPress& key){
    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }

    return false;
}

void ExtendedOverlay::mouseDown (const juce::MouseEvent& event)
{
    if (! dialogBounds().contains (event.position))
        close();
}

void ExtendedOverlay::resized()
{
    const auto dialog = dialogBounds();
    const auto face = faceBounds();

    closeKey.setBounds (juce::roundToInt (face.getRight() - 46.0f),
                        juce::roundToInt (face.getY() + 15.0f), 32, 28);
    footerClose.setBounds (juce::roundToInt (face.getRight() - 112.0f),
                           juce::roundToInt (face.getBottom() - 36.0f), 92, 24);

    if (vintageToggle != nullptr)
        vintageToggle->setBounds (juce::roundToInt (face.getX() + 24.0f),
                                  juce::roundToInt (face.getBottom() - 35.0f), 34, 22);

    auto body = face.reduced (24.0f, 0.0f);
    body.removeFromTop (titleHeight + tabHeight);
    body.removeFromBottom (footerHeight + 12.0f);

    const auto columnWidth = (body.getWidth() - 2.0f * groupGap) / 3.0f;

    const std::vector<std::vector<OverlayGroup*>> columns {
        { groups[0], groups[1] },
        { groups[3], groups[4] },
        { groups[5], groups[6], groups[2] }
    };

    for (size_t column = 0; column < columns.size(); ++column)
    {
        auto totalHeight = 0.0f;

        for (auto* group : columns[column])
            totalHeight += (float) group->getPreferredHeight() + groupGap;

        totalHeight -= groupGap;

        // Never let a column ride up over the tab strip, even if it is over-full.
        auto y = juce::jmax (body.getY(), body.getCentreY() - totalHeight * 0.5f);

        for (auto* group : columns[column])
        {
            const auto height = (float) group->getPreferredHeight();
            group->setBounds (juce::roundToInt (body.getX() + (float) column * (columnWidth + groupGap)),
                              juce::roundToInt (y),
                              juce::roundToInt (columnWidth),
                              juce::roundToInt (height));
            y += height + groupGap;
        }
    }
}

void ExtendedOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.58f));

    const auto dialog = dialogBounds();
    const auto face = faceBounds();

    // Gunmetal frame
    g.setColour (juce::Colour (0xff191a1c));
    g.fillRoundedRectangle (dialog, 12.0f);

    // Brushed aluminium face
    juce::ColourGradient faceGradient (Palette::faceTop, face.getCentreX(), face.getY(),
                                       Palette::faceBottom, face.getCentreX(), face.getBottom(),
                                       false);
    faceGradient.addColour (0.42, Palette::faceMid);
    g.setGradientFill (faceGradient);
    g.fillRoundedRectangle (face, 7.0f);

    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawHorizontalLine ((int) face.getY(), face.getX() + 6.0f, face.getRight() - 6.0f);

    // Title band
    const auto titleArea = face.withHeight (titleHeight);

    g.setColour (Palette::ink);
    g.setFont (type55::ui::font (16.0f, true));
    g.drawText ("TYPE 55", titleArea.withTrimmedLeft (22.0f).withWidth (110.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::line);
    g.fillRect (face.getX() + 136.0f, face.getY() + 19.0f, 1.0f, 16.0f);

    g.setColour (Palette::title);
    g.setFont (type55::ui::font (12.5f, true));
    g.drawText ("EXTENDED", titleArea.withTrimmedLeft (152.0f).withWidth (160.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::line);
    g.drawHorizontalLine ((int) (face.getY() + titleHeight), face.getX(), face.getRight());

    // Tabs
    const auto tabY = face.getY() + titleHeight + 7.0f;
    const auto tab = juce::Rectangle<float> (face.getX() + 24.0f, tabY, 86.0f, 22.0f);

    auto drawTab = [&] (juce::Rectangle<float> bounds, const juce::String& text, bool active)
    {
        if (active)
        {
            g.setColour (juce::Colour (0xff35373b));
            g.fillRoundedRectangle (bounds, 2.0f);
            g.setColour (juce::Colour (0xffeae5d8));
        }
        else
        {
            g.setColour (juce::Colour (0xffc9c4b8));
            g.fillRoundedRectangle (bounds, 2.0f);
            g.setColour (juce::Colour (0xff6b6d6f).withAlpha (0.7f));
        }

        g.setFont (type55::ui::fittedFont (type55::ui::font (12.5f, true),
                                           text, bounds.getWidth() - 6.0f));
        g.drawText (text, bounds, juce::Justification::centred, false);
    };

    drawTab (tab, "EXTENDED", true);
    drawTab (tab.translated (tab.getWidth() + 4.0f, 0.0f), "FX", false);
    drawTab (tab.translated ((tab.getWidth() + 4.0f) * 2.0f, 0.0f), "ARP", false);

    g.setColour (Palette::legendMuted.withAlpha (0.8f));
    g.setFont (type55::ui::font (12.0f, true));
    g.drawText ("VINTAGE CONTROLS UNCHANGED",
                juce::Rectangle<float> (face.getRight() - 260.0f, tabY, 236.0f, 20.0f),
                juce::Justification::centredRight, false);

    g.setColour (Palette::line);
    g.drawHorizontalLine ((int) (tabY + 26.0f), face.getX(), face.getRight());

    // Footer
    g.setColour (Palette::line);
    g.drawHorizontalLine ((int) (face.getBottom() - footerHeight), face.getX(), face.getRight());

    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (12.5f, true));
    g.drawText ("VINTAGE",
                juce::Rectangle<float> (face.getX() + 64.0f, face.getBottom() - 34.0f, 70.0f, 20.0f),
                juce::Justification::centredLeft, false);

    g.setColour (vintageOn ? Palette::accentPerf : Palette::legendMuted);
    g.drawText (vintageOn ? utf8 ("VINTAGE PATH ACTIVE \xc2\xb7 EXTENDED CONTROLS DISABLED")
                          : utf8 ("EXTENDED PATH ACTIVE \xc2\xb7 CHANGES APPLY LIVE"),
                juce::Rectangle<float> (face.getX() + 148.0f, face.getBottom() - 34.0f,
                                        face.getWidth() - 280.0f, 20.0f),
                juce::Justification::centredLeft, false);
}
