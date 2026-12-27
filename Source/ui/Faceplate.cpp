#include "Faceplate.h"

#include "../PluginProcessor.h"
#include "Fonts.h"
#include "Palette.h"
#include "PanelMetrics.h"

namespace
{
    juce::String utf8 (const char* text)
    {
        return juce::String::fromUTF8 (text);
    }

    constexpr float faceX = PanelMetrics::chassisBorder;
    constexpr float faceY = PanelMetrics::chassisBorder;

    const juce::Colour accentVco    = Palette::accentVco;
    const juce::Colour accentMixer  = Palette::accentMixer;
    const juce::Colour accentVcf    = Palette::accentVcf;
    const juce::Colour accentVca    = Palette::accentVca;
    const juce::Colour accentEg     = Palette::accentEg;
    const juce::Colour accentLfo    = Palette::accentLfo;
    const juce::Colour accentPerf   = Palette::accentPerf;

    juce::Colour wash (juce::Colour accent, float alpha)
    {
        return accent.withAlpha (alpha);
    }
}

Faceplate::Faceplate (Type55AudioProcessor& processorToUse)
    : processorRef (processorToUse),
      keyboard (processorToUse.getKeyboardState()),
      meterLeft (std::make_unique<MeterDisplay> (processorToUse, 1, MeterDisplay::Mode::vca1)),
      meterRight (std::make_unique<MeterDisplay> (processorToUse, 2, MeterDisplay::Mode::vca2)),
      overlay (std::make_unique<ExtendedOverlay> (processorToUse)),
      presetDisplay (std::make_unique<PresetDisplay> (processorToUse))
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (keyboard);
    addAndMakeVisible (*meterLeft);
    addAndMakeVisible (*meterRight);
    addAndMakeVisible (extendedButton);
    addAndMakeVisible (*presetDisplay);
    addAndMakeVisible (prevPresetButton);
    addAndMakeVisible (nextPresetButton);

    prevPresetButton.onClick = [this]
    {
        processorRef.getPresetManager().loadRelative (-1);
        presetDisplay->repaint();
    };

    nextPresetButton.onClick = [this]
    {
        processorRef.getPresetManager().loadRelative (1);
        presetDisplay->repaint();
    };

    addChildComponent (*overlay);
    extendedButton.onClick = [this] { overlay->open(); };

    buildSections();

    if (auto* parameter = processorRef.getAPVTS().getParameter ("global_vintageMode"))
    {
        vintageAttachment = std::make_unique<juce::ParameterAttachment> (
            *parameter, [this] (float value) { updateVintageState (value > 0.5f); });

        vintageAttachment->sendInitialUpdate();
    }
}

void Faceplate::updateVintageState (bool vintageOn)
{
    for (auto* section : sections)
        section->setExtendedControlsEnabled (! vintageOn);

    if (overlay != nullptr)
        overlay->setVintageMode (vintageOn);
}

Faceplate::~Faceplate()
{
    for (auto* section : sections)
        section->setLookAndFeel (nullptr);

    setLookAndFeel (nullptr);
}

void Faceplate::buildSections()
{
    auto& state = processorRef.getAPVTS();

    const juce::StringArray footageChoices { "16'", "8'",
                                             utf8 ("5\xe2\x85\x93'"), "4'",
                                             utf8 ("2\xe2\x85\x94'"), "2'" };

    //----------------------------------------------------------------------------------------
    // Row 1 - VCO 1, VCO 2, Mixer
    for (int index = 0; index < 2; ++index)
    {
        const auto voice = juce::String (index + 1);
        auto* section = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(),
                                                   1 + index, "VCO " + voice,
                                                   accentVco,
                                                   wash (accentVco, 0.26f),
                                                   wash (accentVco, 0.10f),
                                                   3, 44.0f));

        section->setBounds ((int) faceX + index * 469, (int) faceY + 136, 469, 246);

        section->addChoice (0, 1, "vco" + voice + "_wave", { "TRI", "SAW", "PULSE" }, { "WAVE" });
        section->addChoice (1, 1, "vco" + voice + "_footage", footageChoices, { "FOOTAGE" });
        section->addKnob   (2, 1, "vco" + voice + "_tune", "TUNE");
        section->addKnob   (0, 2, "vco" + voice + "_pw", "PW");
        section->addKnob   (1, 2, "vco" + voice + "_autoBend", "BEND");
        section->addToggle (2, 2, "vco" + voice + "_on", "ON", false, "OFF");
        section->addFader  (0, "vco" + voice + "_level", { "LEVEL" });
    }

    {
        auto* mixer = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(), 3, "MIXER",
                                                 accentMixer,
                                                 wash (accentMixer, 0.24f),
                                                 wash (accentMixer, 0.09f),
                                                 6, 0.0f));

        mixer->setBounds ((int) faceX + 938, (int) faceY + 136, 530, 246);

        mixer->addFader (0, "mix_noise", { "NOISE" });
        mixer->addFader (1, "mix_ext", { "EXT IN" });
        mixer->addFader (2, "mix_vco1ToVcf1", { "VCO 1", "VCF 1" });
        mixer->addFader (3, "mix_vco1ToVcf2", { "VCO 1", "VCF 2" });
        mixer->addFader (4, "mix_vco2ToVcf2", { "VCO 2", "VCF 2" });
        mixer->addFader (5, "mix_vco2ToVcf1", { "VCO 2", "VCF 1" });
    }

    //----------------------------------------------------------------------------------------
    // Row 2 - VCF 1, VCF 2, VCA 1, VCA 2
    for (int index = 0; index < 2; ++index)
    {
        const auto filter = juce::String (index + 1);
        auto* section = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(),
                                                   4 + index, "VCF " + filter,
                                                   accentVcf,
                                                   wash (accentVcf, 0.25f),
                                                   wash (accentVcf, 0.095f),
                                                   4, 0.0f));

        section->setBounds ((int) faceX + index * 438, (int) faceY + 382, 438, 246);

        section->addChoice (0, 1, "vcf" + filter + "_mode", { "LP", "BP", "HP" }, { "MODE" });
        section->addKnob   (1, 1, "vcf" + filter + "_cutoff", "CUTOFF");
        section->addKnob   (2, 1, "vcf" + filter + "_resonance", "RESONANCE");
        section->addKnob   (3, 1, "vcf" + filter + "_drive", "DRIVE");
        section->addKnob   (0, 2, "vcf" + filter + "_envAmount", "EG AMT");
        section->addKnob   (1, 2, "vcf" + filter + "_lfoAmount", "LFO AMT");
        section->addChoice (2, 2, "vcf" + filter + "_envSource", { "EG 1", "EG 2" }, { "EG SRC" });
        section->addToggle (3, 2, "vcf" + filter + "_on", "ON", false, "OFF");
    }

    for (int index = 0; index < 2; ++index)
    {
        const auto amplifier = juce::String (index + 1);
        auto* section = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(),
                                                   6 + index, "VCA " + amplifier,
                                                   accentVca,
                                                   wash (accentVca, 0.22f),
                                                   wash (accentVca, 0.085f),
                                                   2, 44.0f));

        section->setBounds ((int) faceX + 876 + index * 296, (int) faceY + 382, 296, 246);

        section->addKnob   (0, 1, "vca" + amplifier + "_initial", "INITIAL");
        section->addChoice (1, 1, "vca" + amplifier + "_egSource", { "EG 1", "EG 2" }, { "EG SRC" });
        section->addKnob   (0, 2, "vca" + amplifier + "_lfoAmount", "LFO");
        section->addToggle (1, 2, "vca" + amplifier + "_on", "ON", false, "OFF");
        section->addFader  (0, "vca" + amplifier + "_level", { "LEVEL" });
    }

    //----------------------------------------------------------------------------------------
    // Row 3 - EG 1, EG 2, LFO, Performance
    for (int index = 0; index < 2; ++index)
    {
        const auto envelope = juce::String (index + 1);
        auto* section = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(),
                                                   8 + index, "EG " + envelope,
                                                   accentEg,
                                                   wash (accentEg, 0.25f),
                                                   wash (accentEg, 0.095f),
                                                   6, 0.0f));

        section->setBounds ((int) faceX + index * 387, (int) faceY + 628, 387, 246);

        section->addFader  (0, "eg" + envelope + "_attack", { "A" });
        section->addFader  (1, "eg" + envelope + "_decay", { "D" });
        section->addFader  (2, "eg" + envelope + "_sustain", { "S" });
        section->addFader  (3, "eg" + envelope + "_release", { "R" });
        // Stack RANGE above BEND in one centred column (half a 61.5 du cell to the right
        // of col 4, so the pair sits midway between the former cols 4 and 5).
        constexpr float stackedPairOffset = 30.75f;
        section->addChoice (4, 1, "eg" + envelope + "_range5x", { "x1", "x5" }, { "RANGE" });
        section->addKnob   (4, 2, "eg" + envelope + "_bend", "BEND");
        section->setControlXOffset (4, 1, stackedPairOffset);
        section->setControlXOffset (4, 2, stackedPairOffset);
    }

    {
        auto* lfoSection = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(), 10, "LFO",
                                                      accentLfo,
                                                      wash (accentLfo, 0.24f),
                                                      wash (accentLfo, 0.085f),
                                                      4, 0.0f));

        lfoSection->setBounds ((int) faceX + 774, (int) faceY + 628, 398, 246);

        lfoSection->addKnob   (0, 1, "lfo_rate", "RATE");
        lfoSection->addChoice (1, 1, "lfo_wave", { "SINE", "SAW", "S&H" }, { "WAVE" });
        lfoSection->addToggle (2, 1, "lfo_sync", "SYNC", true, "FREE");
        lfoSection->addToggle (3, 1, "lfo_retrig", "RETRIG", true, "OFF");
        lfoSection->addKnob   (0, 2, "lfo_pitch", "PITCH");
        lfoSection->addKnob   (1, 2, "lfo_pwm", "PWM");
        lfoSection->addKnob   (2, 2, "lfo_filter", "FILTER");
        lfoSection->addKnob   (3, 2, "lfo_vca", "VCA");
    }

    {
        auto* performance = sections.add (new Section (state, lookAndFeel, processorRef.getMidiLearnManager(), 11, "PERFORMANCE",
                                                       accentPerf,
                                                       wash (accentPerf, 0.21f),
                                                       wash (accentPerf, 0.08f),
                                                       3, 0.0f));

        performance->setBounds ((int) faceX + 1172, (int) faceY + 628, 296, 246);

        performance->addKnob   (0, 1, "global_masterVolume", "MASTER");
        performance->addKnob   (1, 1, "global_masterTune", "TUNE");
        performance->addKnob   (2, 1, "global_glide", "GLIDE");
        performance->addKnob   (0, 2, "global_brilliance", "BRILLIANCE");
        performance->addChoice (1, 2, "global_voiceMode", { "MONO", "DUO", "POLY" }, { "VOICE" });
        performance->addChoice (2, 2, "global_brillianceTarget", { "BOTH", "VCF 1", "VCF 2" },
                                { "TARGET" }, true);
    }

    for (auto* section : sections)
        addAndMakeVisible (section);
}

void Faceplate::resized()
{
    keyboard.setBounds (keysArea().toNearestInt());

    const auto meterWidth = 206;
    const auto meterHeight = 100;

    meterLeft->setBounds (juce::roundToInt (faceX + 664.0f), juce::roundToInt (faceY + 18.0f),
                          meterWidth, meterHeight);
    meterRight->setBounds (juce::roundToInt (faceX + 664.0f + 224.0f),
                           juce::roundToInt (faceY + 18.0f), meterWidth, meterHeight);

    extendedButton.setBounds (juce::roundToInt (faceX + 1118.0f),
                              juce::roundToInt (faceY + 92.0f), 62, 17);

    presetDisplay->setBounds (juce::roundToInt (faceX + 452.0f),
                              juce::roundToInt (faceY + 36.0f), 190, 52);

    prevPresetButton.setBounds (juce::roundToInt (faceX + 520.0f),
                                juce::roundToInt (faceY + 92.0f), 24, 18);
    nextPresetButton.setBounds (juce::roundToInt (faceX + 550.0f),
                                juce::roundToInt (faceY + 92.0f), 24, 18);

    overlay->setBounds (getLocalBounds());
}

juce::Rectangle<float> Faceplate::keybedArea() const
{
    return { faceX, faceY + PanelMetrics::keybedY,
             (float) PanelMetrics::canvasWidth - PanelMetrics::chassisBorder * 2.0f,
             PanelMetrics::keybedHeight };
}

juce::Rectangle<float> Faceplate::keysArea() const
{
    auto inner = keybedArea().reduced (PanelMetrics::keybedPadX, PanelMetrics::keybedPadY);
    inner.removeFromLeft (PanelMetrics::wheelsWidth + PanelMetrics::keybedGap);

    return inner;
}

juce::Rectangle<float> Faceplate::wheelArea (int which) const
{
    auto inner = keybedArea().reduced (PanelMetrics::keybedPadX, PanelMetrics::keybedPadY);

    const auto block = inner.removeFromLeft (PanelMetrics::wheelsWidth);
    const auto slotsWidth = PanelMetrics::wheelSlotW * 2.0f + PanelMetrics::wheelGap;
    const auto left = block.getX() + (block.getWidth() - slotsWidth) * 0.5f;

    juce::Rectangle<float> slot (left + (which == 1 ? 0.0f
                                                    : PanelMetrics::wheelSlotW + PanelMetrics::wheelGap),
                                 block.getY() + (block.getHeight() - PanelMetrics::wheelSlotH) * 0.5f,
                                 PanelMetrics::wheelSlotW,
                                 PanelMetrics::wheelSlotH);

    return slot.withSizeKeepingCentre (PanelMetrics::wheelBodyW, PanelMetrics::wheelBodyH);
}

void Faceplate::paint (juce::Graphics& g)
{
    paintChassis (g);
    paintFaceplate (g);
}

void Faceplate::paintChassis (juce::Graphics& g)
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

void Faceplate::paintFaceplate (juce::Graphics& g)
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

void Faceplate::paintHeader (juce::Graphics& g)
{
    const auto faceWidth = (float) PanelMetrics::canvasWidth - PanelMetrics::chassisBorder * 2.0f;
    const auto headerBottom = faceY + PanelMetrics::headerHeight;

    g.setColour (Palette::line);
    g.drawHorizontalLine ((int) headerBottom, faceX, faceX + faceWidth);
    g.setColour (juce::Colours::white.withAlpha (0.62f));
    g.drawHorizontalLine ((int) headerBottom + 1, faceX, faceX + faceWidth);

    const auto left = faceX + PanelMetrics::headerPadding;

    // The brand lockup is vertically centred on the program window (which spans
    // faceY+36 .. faceY+88), so the wordmark occupies exactly the same band.
    const auto brandTop = faceY + 18.0f;

    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (8.0f, true));
    g.drawText (utf8 ("STUDIO INSTRUMENT \xc2\xb7 1978"),
                juce::Rectangle<float> (left, brandTop, 400.0f, 12.0f),
                juce::Justification::centredLeft, false);

    const auto wordTop = brandTop + 18.0f;
    const auto wordFont = type55::ui::font (49.0f);
    const auto typeWidth = type55::ui::textWidth (wordFont, "TYPE");

    g.setColour (Palette::ink);
    g.setFont (wordFont);
    g.drawText ("TYPE", juce::Rectangle<float> (left, wordTop, 220.0f, 52.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::ink.withAlpha (0.92f));
    g.drawText ("55",
                juce::Rectangle<float> (left + typeWidth + 0.30f * 49.0f, wordTop, 90.0f, 52.0f),
                juce::Justification::centredLeft, false);

    g.setColour (Palette::sub);
    g.setFont (type55::ui::font (8.5f));
    g.drawText ("TWO-CHANNEL ANALOGUE SYNTHESIZER",
                juce::Rectangle<float> (left, wordTop + 60.0f, 400.0f, 12.0f),
                juce::Justification::centredLeft, false);

    paintProgramWindow (g);
    paintUtility (g);
    paintModelPlate (g);
}

void Faceplate::paintProgramWindow (juce::Graphics& g)
{
    const auto x = faceX + 452.0f;
    const auto width = 190.0f;

    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (6.2f, true));
    g.drawText ("PROGRAM", juce::Rectangle<float> (x, faceY + 24.0f, width, 10.0f),
                juce::Justification::centred, false);
}

void Faceplate::paintUtility (juce::Graphics& g)
{
    const auto centreX = faceX + 1117.0f + 32.0f;

    // Power lamp
    const auto lamp = juce::Rectangle<float> (10.0f, 10.0f)
                          .withCentre ({ centreX, faceY + 36.0f });

    g.setColour (Palette::amber.withAlpha (0.18f));
    g.fillEllipse (lamp.expanded (4.0f));

    juce::ColourGradient glow (juce::Colour (0xffffe0ac), lamp.getCentreX() - 2.0f,
                               lamp.getY() + 2.0f,
                               juce::Colour (0xff7a3f0e), lamp.getCentreX() + 3.0f,
                               lamp.getBottom(), true);
    g.setGradientFill (glow);
    g.fillEllipse (lamp);

    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillEllipse (lamp.withSizeKeepingCentre (3.0f, 3.0f));

    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (6.2f, true));
    g.drawText ("POWER", juce::Rectangle<float> (centreX - 30.0f, faceY + 46.0f, 60.0f, 10.0f),
                juce::Justification::centred, false);
}

void Faceplate::paintModelPlate (juce::Graphics& g)
{
    const juce::Rectangle<float> plate (faceX + 1203.0f, faceY + 20.0f, 235.0f, 96.0f);

    g.setColour (juce::Colour (0xffd4cfc4));
    g.fillRoundedRectangle (plate, 3.0f);

    g.setColour (Palette::line);
    g.drawRoundedRectangle (plate.reduced (0.5f), 3.0f, 1.0f);

    // Plate screws
    const auto screw = [&] (float x, float y)
    {
        g.setColour (juce::Colour (0xff9c968a));
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x, y }));
        g.setColour (juce::Colour (0xff2c2b27));
        g.drawHorizontalLine ((int) y, x - 1.5f, x + 1.5f);
    };

    screw (plate.getX() + 7.0f, plate.getY() + 7.0f);
    screw (plate.getRight() - 7.0f, plate.getY() + 7.0f);

    g.setColour (Palette::ink);
    g.setFont (type55::ui::font (12.0f, true));
    g.drawText ("TYPE 55", plate.withTrimmedTop (9.0f).withHeight (16.0f),
                juce::Justification::centred, false);

    g.setFont (type55::ui::font (6.8f, true));

    const auto row = [&] (float offset, const juce::String& leftText, const juce::String& rightText)
    {
        const auto y = plate.getY() + offset;
        const auto half = plate.getWidth() * 0.5f;

        g.setColour (Palette::ink.withAlpha (0.85f));
        g.drawText (leftText, juce::Rectangle<float> (plate.getX() + 12.0f, y, half - 14.0f, 10.0f),
                    juce::Justification::centredLeft, false);

        g.setColour (Palette::legendMuted);
        g.drawText (rightText, juce::Rectangle<float> (plate.getX() + half, y, half - 12.0f, 10.0f),
                    juce::Justification::centredRight, false);
    };

    row (32.0f, "ANALOGUE SYNTHESIZER", "MODEL 55");
    row (46.0f, "SERIAL No. 0055", "50/60 Hz");
    row (60.0f, "STUDIO INSTRUMENT", "30 W");
}

void Faceplate::paintKeybed (juce::Graphics& g)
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

void Faceplate::paintWheels (juce::Graphics& g)
{
    juce::Rectangle<float> slots[3];

    for (int which = 1; which <= 2; ++which)
    {
        const auto wheel = wheelArea (which);
        const auto slot = wheel.expanded (4.0f, 9.0f);
        slots[which] = slot;

        juce::ColourGradient slotGradient (juce::Colour (0xff2c2d30), 0.0f, slot.getY(),
                                           juce::Colour (0xff141516), 0.0f, slot.getBottom(),
                                           false);
        g.setGradientFill (slotGradient);
        g.fillRoundedRectangle (slot, 3.0f);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (slot.reduced (0.5f), 3.0f, 1.0f);

        juce::ColourGradient body (juce::Colour (0xff4a4c50), 0.0f, wheel.getY(),
                                   juce::Colour (0xff26282b), 0.0f, wheel.getBottom(), false);
        g.setGradientFill (body);
        g.fillRoundedRectangle (wheel, 4.0f);

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (wheel.reduced (1.0f), 4.0f, 1.0f);

        g.setColour (juce::Colours::black.withAlpha (0.25f));

        for (float y = wheel.getY() + 6.0f; y < wheel.getBottom() - 4.0f; y += 6.0f)
            g.drawHorizontalLine ((int) y, wheel.getX() + 3.0f, wheel.getRight() - 3.0f);

        const auto value = which == 1 ? pitchValue : modValue;
        const auto travel = wheel.getHeight() * 0.5f - 8.0f;
        const auto centreY = wheel.getCentreY();
        const auto markerY = which == 1 ? centreY - value * travel
                                        : wheel.getBottom() - 8.0f - value * (wheel.getHeight() - 16.0f);

        g.setColour (Palette::knobPointer.withAlpha (0.9f));
        g.fillRoundedRectangle (wheel.getX() + 2.0f, markerY - 1.0f,
                                wheel.getWidth() - 4.0f, 2.0f, 1.0f);
    }

    g.setColour (Palette::legendMuted);
    g.setFont (type55::ui::font (6.5f, true));

    g.drawText ("PITCH", slots[1].withTop (slots[1].getBottom() + 2.0f).withHeight (10.0f),
                juce::Justification::centred, false);
    g.drawText ("MOD", slots[2].withTop (slots[2].getBottom() + 2.0f).withHeight (10.0f),
                juce::Justification::centred, false);
}

void Faceplate::mouseDown (const juce::MouseEvent& event)
{
    for (int which = 1; which <= 2; ++which)
    {
        if (wheelArea (which).expanded (6.0f, 10.0f).contains (event.position))
        {
            draggingWheel = which;
            dragStartValue = which == 1 ? pitchValue : modValue;
            dragStartY = event.position.y;
            return;
        }
    }
}

void Faceplate::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingWheel == 0)
        return;

    const auto delta = (dragStartY - event.position.y) / 100.0f;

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

void Faceplate::mouseUp (const juce::MouseEvent&)
{
    if (draggingWheel == 1)
    {
        pitchValue = 0.0f;
        processorRef.setPitchWheel (0.0f);
        repaint();
    }

    draggingWheel = 0;
}
