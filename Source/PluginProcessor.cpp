#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::NormalisableRange<float> unitRange()
    {
        return { 0.0f, 1.0f, 0.001f };
    }
    juce::NormalisableRange<float> timeRange()
    {
        return { 0.001f, 10.0f, 0.0f, 0.3f };
    }

    juce::NormalisableRange<float> frequencyRange (float lo, float hi, float skew)
    {
        return { lo, hi, 0.0f, skew };
    }
}

Type55AudioProcessor::Type55AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      presetManager (apvts),
      midiLearnManager (apvts),
      tuningManager (apvts)
{
    cacheParameterPointers();
}

void Type55AudioProcessor::cacheParameterPointers()
{
    const auto& parameters = getParameters();

    for (auto* parameter : parameters)
        if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
            if (auto* raw = apvts.getRawParameterValue (withID->paramID))
                paramPointers.emplace (withID->paramID, raw);
}

float Type55AudioProcessor::value (const char* id) const
{
    const auto it = paramPointers.find (juce::String (id));
    return it != paramPointers.end() ? it->second->load() : 0.0f;
}

juce::AudioProcessorValueTreeState::ParameterLayout Type55AudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&layout] (const juce::String& id, const juce::String& name,
                               juce::NormalisableRange<float> range, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, defaultValue));
    };

    auto addChoice = [&layout] (const juce::String& id, const juce::String& name,
                                const juce::StringArray& choices, int defaultIndex)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { id, 1 }, name, choices, defaultIndex));
    };

    auto addBool = [&layout] (const juce::String& id, const juce::String& name, bool defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { id, 1 }, name, defaultValue));
    };

    // Global / performance
    addFloat  ("global_masterVolume", "Master Volume", unitRange(), 0.8f);
    addFloat  ("global_masterTune", "Master Tune", { -100.0f, 100.0f, 0.1f }, 0.0f);
    addFloat  ("global_glide", "Glide", { 0.0f, 3.5f, 0.001f }, 0.0f);
    addFloat  ("global_pitchBendRange", "Pitch Bend Range", { 0.0f, 24.0f, 1.0f }, 2.0f);
    addChoice ("global_voiceMode", "Voice Mode", { "MONO", "DUO", "POLY" }, 0);
    addChoice ("global_polyVoices", "Poly Voices", { "2", "4", "8" }, 1);
    addChoice ("global_notePriority", "Note Priority", { "LAST", "LOW", "HIGH" }, 0);
    addFloat  ("global_brilliance", "Brilliance", { -1.0f, 1.0f, 0.001f }, 0.0f);
    addChoice ("global_brillianceTarget", "Brilliance Target", { "BOTH", "VCF 1", "VCF 2" }, 0);
    addFloat  ("global_drift", "Drift", unitRange(), 0.0f);
    addFloat  ("global_variance", "Variance", unitRange(), 0.0f);
    addChoice ("global_quality", "Quality", { "1x", "2x", "4x", "8x" }, 0);
    addBool   ("global_vintageMode", "Vintage Mode", true);

    // Oscillators
    for (int vco = 1; vco <= 2; ++vco)
    {
        const auto n = juce::String (vco);
        addChoice ("vco" + n + "_wave", "VCO " + n + " Wave", { "TRI", "SAW", "PULSE" }, 1);
        addChoice ("vco" + n + "_footage", "VCO " + n + " Footage",
                   { "16'", "8'", "5 1/3'", "4'", "2 2/3'", "2'" }, 1);
        addFloat  ("vco" + n + "_tune", "VCO " + n + " Tune", { -12.0f, 12.0f, 0.01f }, 0.0f);
        addFloat  ("vco" + n + "_pw", "VCO " + n + " Pulse Width", { 0.05f, 0.95f, 0.001f }, 0.5f);
        addFloat  ("vco" + n + "_level", "VCO " + n + " Level", unitRange(), 0.8f);
        addFloat  ("vco" + n + "_autoBend", "VCO " + n + " Auto Bend", unitRange(), 0.0f);
        addBool   ("vco" + n + "_on", "VCO " + n + " On", true);
    }

    // Mixer
    addFloat ("mix_noise", "Noise Level", unitRange(), 0.0f);
    addFloat ("mix_ext", "External Input", unitRange(), 0.0f);
    addFloat ("mix_vco1ToVcf1", "VCO 1 to VCF 1", unitRange(), 1.0f);
    addFloat ("mix_vco1ToVcf2", "VCO 1 to VCF 2", unitRange(), 1.0f);
    addFloat ("mix_vco2ToVcf2", "VCO 2 to VCF 2", unitRange(), 1.0f);
    addFloat ("mix_vco2ToVcf1", "VCO 2 to VCF 1", unitRange(), 0.0f);
    addFloat ("mix_noiseToVcf2", "Noise to VCF 2", unitRange(), 0.0f);

    // Filters
    for (int vcf = 1; vcf <= 2; ++vcf)
    {
        const auto n = juce::String (vcf);
        addChoice ("vcf" + n + "_mode", "VCF " + n + " Mode", { "LP", "BP", "HP" }, 0);
        addFloat  ("vcf" + n + "_cutoff", "VCF " + n + " Cutoff",
                   frequencyRange (20.0f, 20000.0f, 0.25f), vcf == 1 ? 1200.0f : 1800.0f);
        addFloat  ("vcf" + n + "_resonance", "VCF " + n + " Resonance", unitRange(), 0.2f);
        addFloat  ("vcf" + n + "_envAmount", "VCF " + n + " EG Amount", { -1.0f, 1.0f, 0.001f }, 0.4f);
        addChoice ("vcf" + n + "_envSource", "VCF " + n + " EG Source", { "EG 1", "EG 2" }, 0);
        addFloat  ("vcf" + n + "_lfoAmount", "VCF " + n + " LFO Amount", unitRange(), 0.0f);
        addFloat  ("vcf" + n + "_keyTrack", "VCF " + n + " Key Track", unitRange(), 0.0f);
        addFloat  ("vcf" + n + "_drive", "VCF " + n + " Drive", unitRange(), 0.0f);
        addBool   ("vcf" + n + "_on", "VCF " + n + " On", true);
    }

    // Amplifiers
    for (int vca = 1; vca <= 2; ++vca)
    {
        const auto n = juce::String (vca);
        addFloat  ("vca" + n + "_level", "VCA " + n + " Level", unitRange(), 0.9f);
        addFloat  ("vca" + n + "_initial", "VCA " + n + " Initial Level", unitRange(), 0.0f);
        addChoice ("vca" + n + "_egSource", "VCA " + n + " EG Source", { "EG 1", "EG 2" }, 0);
        addFloat  ("vca" + n + "_lfoAmount", "VCA " + n + " LFO Amount", unitRange(), 0.0f);
        addBool   ("vca" + n + "_on", "VCA " + n + " On", true);
    }

    // Envelopes
    for (int eg = 1; eg <= 2; ++eg)
    {
        const auto n = juce::String (eg);
        addFloat ("eg" + n + "_attack", "EG " + n + " Attack", timeRange(), 0.005f);
        addFloat ("eg" + n + "_decay", "EG " + n + " Decay", timeRange(), 0.35f);
        addFloat ("eg" + n + "_sustain", "EG " + n + " Sustain", unitRange(), 0.75f);
        addFloat ("eg" + n + "_release", "EG " + n + " Release", timeRange(), 0.30f);
        addBool  ("eg" + n + "_range5x", "EG " + n + " 5x Range", false);
        addFloat ("eg" + n + "_bend", "EG " + n + " Bend", unitRange(), 0.0f);
    }

    // LFO
    addFloat  ("lfo_rate", "LFO Rate", frequencyRange (0.05f, 100.0f, 0.4f), 5.0f);
    addChoice ("lfo_wave", "LFO Wave", { "SINE", "SAW", "S&H" }, 0);
    addFloat  ("lfo_pitch", "LFO to Pitch", unitRange(), 0.0f);
    addFloat  ("lfo_pwm", "LFO to Pulse Width", unitRange(), 0.0f);
    addFloat  ("lfo_filter", "LFO to Filter", unitRange(), 0.0f);
    addFloat  ("lfo_vca", "LFO to VCA", unitRange(), 0.0f);
    addBool   ("lfo_sync", "LFO Tempo Sync", false);
    addBool   ("lfo_retrig", "LFO Retrigger", false);

    // Extended performance and oscillator options
    addFloat  ("perf_velocityToVca", "Velocity to VCA", unitRange(), 0.0f);
    addFloat  ("perf_velocityToVcf", "Velocity to VCF", unitRange(), 0.0f);
    addFloat  ("perf_aftertouchToVcf", "Aftertouch to VCF", unitRange(), 0.0f);
    addFloat  ("perf_aftertouchToLfo", "Aftertouch to LFO", unitRange(), 0.0f);
    addChoice ("perf_velocityCurve", "Velocity Curve", { "LIN", "SOFT", "HARD" }, 0);
    addFloat  ("global_octaveShift", "Octave Shift", { -2.0f, 2.0f, 1.0f }, 0.0f);
    addFloat  ("global_transpose", "Transpose", { -12.0f, 12.0f, 1.0f }, 0.0f);
    addFloat  ("global_midiChannel", "MIDI Channel", { 0.0f, 16.0f, 1.0f }, 0.0f);
    addBool   ("osc_sync", "Oscillator Sync", false);
    addFloat  ("osc_crossMod", "Cross Modulation", unitRange(), 0.0f);
    addFloat  ("osc_subLevel", "Sub Oscillator", unitRange(), 0.0f);
    addFloat  ("vcf_filterFm", "Filter FM", unitRange(), 0.0f);
    addChoice ("global_tuningMode", "Tuning", { "EQUAL", "JUST", "SCALA" }, 0);
    addChoice ("global_tuningRoot", "Tuning Root",
               { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);

    return layout;
}

type55::Params Type55AudioProcessor::buildParams() const
{
    type55::Params p;

    p.masterVolume      = value ("global_masterVolume");
    p.masterTuneCents   = value ("global_masterTune");
    p.glideSeconds      = value ("global_glide");
    p.pitchBendRange    = value ("global_pitchBendRange");
    p.pitchWheel        = pitchWheel.load();
    p.modWheel          = modWheel.load();
    p.voiceMode         = (int) value ("global_voiceMode");
    p.polyVoiceCount    = value ("global_polyVoices") < 0.5f ? 2
                            : value ("global_polyVoices") < 1.5f ? 4 : 8;
    p.notePriority      = (int) value ("global_notePriority");
    p.brilliance        = value ("global_brilliance");
    p.brillianceTarget  = (int) value ("global_brillianceTarget");
    p.drift             = value ("global_drift");
    p.variance          = value ("global_variance");
    p.quality           = (int) value ("global_quality");
    p.vintageMode       = value ("global_vintageMode") > 0.5f;

    auto readVco = [] (type55::Params::VcoSettings& v, const char* prefix,
                       auto getValue, float tuneScale)
    {
        const auto id = [prefix] (const char* field) { return juce::String (prefix) + field; };

        v.wave     = (int) getValue (id ("_wave"));
        v.footage  = (int) getValue (id ("_footage"));
        v.tune     = getValue (id ("_tune")) * tuneScale;
        v.pw       = getValue (id ("_pw"));
        v.level    = getValue (id ("_level"));
        v.autoBend = getValue (id ("_autoBend"));
        v.on       = getValue (id ("_on")) > 0.5f;
    };

    auto getValue = [this] (const juce::String& id) { return value (id.toRawUTF8()); };

    readVco (p.vco1, "vco1", getValue, 0.01f);  // cents -> semitones
    readVco (p.vco2, "vco2", getValue, 1.0f);   // semitones

    p.mix.noise       = value ("mix_noise");
    p.mix.ext         = value ("mix_ext");
    p.mix.vco1ToVcf1  = value ("mix_vco1ToVcf1");
    p.mix.vco1ToVcf2  = value ("mix_vco1ToVcf2");
    p.mix.vco2ToVcf2  = value ("mix_vco2ToVcf2");
    p.mix.vco2ToVcf1  = value ("mix_vco2ToVcf1");
    p.mix.noiseToVcf2 = value ("mix_noiseToVcf2");

    auto readVcf = [] (type55::Params::VcfSettings& v, const char* prefix, auto getValue)
    {
        const auto id = [prefix] (const char* field) { return juce::String (prefix) + field; };

        v.mode      = (int) getValue (id ("_mode"));
        v.cutoff    = getValue (id ("_cutoff"));
        v.resonance = getValue (id ("_resonance"));
        v.envAmount = getValue (id ("_envAmount"));
        v.envSource = (int) getValue (id ("_envSource"));
        v.lfoAmount = getValue (id ("_lfoAmount"));
        v.keyTrack  = getValue (id ("_keyTrack"));
        v.drive     = getValue (id ("_drive"));
        v.on        = getValue (id ("_on")) > 0.5f;
    };

    readVcf (p.vcf1, "vcf1", getValue);
    readVcf (p.vcf2, "vcf2", getValue);

    auto readVca = [] (type55::Params::VcaSettings& v, const char* prefix, auto getValue)
    {
        const auto id = [prefix] (const char* field) { return juce::String (prefix) + field; };

        v.level     = getValue (id ("_level"));
        v.initial   = getValue (id ("_initial"));
        v.egSource  = (int) getValue (id ("_egSource"));
        v.lfoAmount = getValue (id ("_lfoAmount"));
        v.on        = getValue (id ("_on")) > 0.5f;
    };

    readVca (p.vca1, "vca1", getValue);
    readVca (p.vca2, "vca2", getValue);

    auto readEg = [] (type55::Params::EgSettings& e, const char* prefix, auto getValue)
    {
        const auto id = [prefix] (const char* field) { return juce::String (prefix) + field; };

        e.attack  = getValue (id ("_attack"));
        e.decay   = getValue (id ("_decay"));
        e.sustain = getValue (id ("_sustain"));
        e.release = getValue (id ("_release"));
        e.range5x = getValue (id ("_range5x")) > 0.5f;
        e.bend    = getValue (id ("_bend"));
    };

    readEg (p.eg1, "eg1", getValue);
    readEg (p.eg2, "eg2", getValue);

    p.lfo.rate   = value ("lfo_rate");
    p.lfo.wave   = (int) value ("lfo_wave");
    p.lfo.pitch  = value ("lfo_pitch");
    p.lfo.pwm    = value ("lfo_pwm");
    p.lfo.filter = value ("lfo_filter");
    p.lfo.vca    = value ("lfo_vca");
    p.lfo.sync   = value ("lfo_sync") > 0.5f;
    p.lfo.retrig = value ("lfo_retrig") > 0.5f;

    p.velocityToVca   = value ("perf_velocityToVca");
    p.velocityToVcf   = value ("perf_velocityToVcf");
    p.aftertouchToVcf = value ("perf_aftertouchToVcf");
    p.aftertouchToLfo = value ("perf_aftertouchToLfo");
    p.velocityCurve   = (int) value ("perf_velocityCurve");
    p.octaveShift     = (int) value ("global_octaveShift");
    p.transpose       = (int) value ("global_transpose");
    p.oscSync         = value ("osc_sync") > 0.5f;
    p.crossMod        = value ("osc_crossMod");
    p.subLevel        = value ("osc_subLevel");
    p.filterFm        = value ("vcf_filterFm");
    p.tuningMode      = (int) value ("global_tuningMode");
    p.tuningRoot      = (int) value ("global_tuningRoot");

    if (auto* head = getPlayHead())
        if (auto position = head->getPosition())
            if (auto hostBpm = position->getBpm())
                p.bpm = (float) *hostBpm;

    if (auto* rateParameter = apvts.getParameter ("lfo_rate"))
        p.lfoRateNorm = rateParameter->getValue();

    tuningManager.fill (p);

    // Vintage path: the original circuit only. Extended modulation, routing and tuning are
    // neutralised in the snapshot, so the face and overlay can keep their settings.
    if (p.vintageMode)
    {
        p.velocityToVca   = 0.0f;
        p.velocityToVcf   = 0.0f;
        p.aftertouchToVcf = 0.0f;
        p.aftertouchToLfo = 0.0f;
        p.velocityCurve   = 0;
        p.octaveShift     = 0;
        p.transpose       = 0;
        p.oscSync         = false;
        p.crossMod        = 0.0f;
        p.subLevel        = 0.0f;
        p.filterFm        = 0.0f;
        p.drift           = 0.0f;
        p.variance        = 0.0f;
        p.vcf1.keyTrack   = 0.0f;
        p.vcf2.keyTrack   = 0.0f;
        p.mix.noiseToVcf2 = 0.0f;
        p.tuningMode      = 0;
        p.lfo.sync        = false;
        p.eg1.bend        = 0.0f;
        p.eg2.bend        = 0.0f;
    }

    return p;
}

void Type55AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    keyboardState.reset();
    engine.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void Type55AudioProcessor::releaseResources()
{
    keyboardState.reset();
    engine.reset();
}

bool Type55AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet().isDisabled();
}

void Type55AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numInputChannels  = getTotalNumInputChannels();
    const auto numOutputChannels = getTotalNumOutputChannels();

    for (auto channel = numInputChannels; channel < numOutputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    const auto channelFilter = (int) value ("global_midiChannel");

    if (channelFilter > 0)
    {
        juce::MidiBuffer filtered;

        for (const auto metadata : midiMessages)
        {
            const auto message = metadata.getMessage();

            if (message.getChannel() == channelFilter)
                filtered.addEvent (message, metadata.samplePosition);
        }

        midiMessages.swapWith (filtered);
    }

    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isController())
            midiLearnManager.handleController (message.getControllerNumber(),
                                               message.getChannel(),
                                               message.getControllerValue());
    }

    engine.setParams (buildParams());
    engine.process (buffer, midiMessages);
}

juce::AudioProcessorEditor* Type55AudioProcessor::createEditor()
{
    return new Type55AudioProcessorEditor (*this);
}

void Type55AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState().createXml())
        copyXmlToBinary (*state, destData);
}

void Type55AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto state = getXmlFromBinary (data, sizeInBytes))
        if (state->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*state));
            midiLearnManager.restoreFromState();
            tuningManager.restoreFromState();
            presetManager.refresh();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Type55AudioProcessor();
}
