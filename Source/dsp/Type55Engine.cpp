#include "Type55Engine.h"

#include <algorithm>

namespace type55
{

void Engine::prepare (double newSampleRate, int maximumBlockSize, int numOutputChannels)
{
    sampleRate     = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    blockSize      = juce::jmax (1, maximumBlockSize);
    outputChannels = juce::jmax (1, numOutputChannels);

    vco1.prepare (sampleRate);
    vco2.prepare (sampleRate);
    vcf1.prepare (sampleRate);
    vcf2.prepare (sampleRate);
    eg1.prepare (sampleRate);
    eg2.prepare (sampleRate);
    lfo.prepare (sampleRate);

    reset();
}

void Engine::reset()
{
    vco1.reset();
    vco2.reset();
    vcf1.reset();
    vcf2.reset();
    eg1.reset();
    eg2.reset();
    lfo.reset();

    heldOrder.clear();
    std::fill (std::begin (held), std::end (held), false);

    gate1 = false;
    gate2 = false;
    note1 = -1;
    note2 = -1;
    playedNote1 = playedNote2 = 60.0f;
    velocity = 1.0f;
    currentFreq1 = currentFreq2 = targetFreq1 = targetFreq2 = 440.0;
    autoBendValue = 0.0f;
    midiPitchBend = 0.0f;
    midiModWheel = 0.0f;
    aftertouch = 0.0f;
    shapedVelocity = 1.0f;
    lastOsc2 = 0.0f;
    subPhase = 0.0;
    driftPhase1 = driftPhase2 = 0.0;
}

void Engine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) noexcept
{
    const auto numSamples  = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    meterSum1 = 0.0;
    meterSum2 = 0.0;
    meterSamples = 0;

    float* channels[2] = { buffer.getWritePointer (0), nullptr };

    if (numChannels > 1)
        channels[1] = buffer.getWritePointer (1);

    if (note1 >= 0 || note2 >= 0)
        updateAssignments();

    int position = 0;

    for (const auto metadata : midi)
    {
        const auto eventPosition = juce::jlimit (0, numSamples, metadata.samplePosition);

        if (eventPosition > position)
        {
            render (channels, numChannels, position, eventPosition - position);
            position = eventPosition;
        }

        handleMidi (metadata.getMessage());
    }

    if (position < numSamples)
        render (channels, numChannels, position, numSamples - position);

    if (meterSamples > 0)
    {
        meterLevel[0].store ((float) std::sqrt (meterSum1 / (double) meterSamples),
                             std::memory_order_relaxed);
        meterLevel[1].store ((float) std::sqrt (meterSum2 / (double) meterSamples),
                             std::memory_order_relaxed);
    }

    scopeWritePos.store (scopePos, std::memory_order_relaxed);

    midi.clear();
}

void Engine::readScope (int tap, float* destination, int count) const noexcept
{
    if (destination == nullptr || count <= 0)
        return;

    const auto tapIndex = juce::jlimit (0, (int) ScopeTap::count - 1, tap);
    const auto clamped = juce::jmin (count, scopeSize);
    const auto end = scopeWritePos.load (std::memory_order_relaxed);
    const auto start = end - clamped;

    for (int i = 0; i < clamped; ++i)
        destination[i] = scopeData[(size_t) tapIndex][(size_t) (start + i) & (size_t) (scopeSize - 1)];
}

void Engine::render (float* const* channels, int numChannels, int startSample, int numSamples) noexcept
{
    eg1.set (params.eg1.attack, params.eg1.decay, params.eg1.sustain, params.eg1.release,
             params.eg1.range5x);
    eg2.set (params.eg2.attack, params.eg2.decay, params.eg2.sustain, params.eg2.release,
             params.eg2.range5x);

    const auto masterTuneRatio = (float) std::exp2 (params.masterTuneCents / 1200.0f);
    const auto bend = juce::jlimit (-1.0f, 1.0f, params.pitchWheel + midiPitchBend);
    const auto bendRatio = (float) std::exp2 (bend * params.pitchBendRange / 12.0f);
    const auto glideCoefLocal = params.glideSeconds <= 0.001f
                                    ? 1.0f
                                    : (float) (1.0 - std::exp (-1.0 / (params.glideSeconds * sampleRate)));
    const auto autoBendLocal = (float) (1.0 - std::exp (-1.0 / (0.15 * sampleRate)));

    const auto modDepth = juce::jmax (params.modWheel, midiModWheel);

    const auto driftRate1 = juce::MathConstants<double>::twoPi * 0.07 / sampleRate;
    const auto driftRate2 = juce::MathConstants<double>::twoPi * 0.11 / sampleRate;

    const auto brilliance1 = (params.brillianceTarget == 0 || params.brillianceTarget == 1)
                                 ? params.brilliance * 3.0f : 0.0f;
    const auto brilliance2 = (params.brillianceTarget == 0 || params.brillianceTarget == 2)
                                 ? params.brilliance * 3.0f : 0.0f;

    const auto velocityGain = 1.0f - params.velocityToVca + params.velocityToVca * shapedVelocity;
    const auto velocityOctaves = params.velocityToVcf * (shapedVelocity - 0.5f) * 4.0f;
    const auto aftertouchOctaves = params.aftertouchToVcf * aftertouch * 4.0f;
    const auto aftertouchLfo = params.aftertouchToLfo * aftertouch * 0.20f;
    const auto crossModRatio = (float) std::exp2 (params.crossMod * lastOsc2 * 2.0f / 12.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        currentFreq1 += (targetFreq1 - currentFreq1) * glideCoefLocal;
        currentFreq2 += (targetFreq2 - currentFreq2) * glideCoefLocal;

        const auto lfoValue = lfo.process (params.lfo.wave, params.lfo.rate);
        const auto env1 = eg1.process();
        const auto env2 = eg2.process();

        lastEnv1 = env1;
        lastEnv2 = env2;

        autoBendValue *= (1.0f - autoBendLocal);

        const auto drift1 = (float) std::sin (driftPhase1) * params.drift * 9.0f;
        const auto drift2 = (float) std::sin (driftPhase2) * params.drift * 9.0f;
        const auto variance2 = params.variance * 7.0f;

        driftPhase1 += driftRate1;
        driftPhase2 += driftRate2;

        const auto voicedFreq1 = currentFreq1 * bendRatio * masterTuneRatio;
        const auto voicedFreq2 = currentFreq2 * bendRatio * masterTuneRatio;

        const auto pw1 = juce::jlimit (0.05f, 0.95f,
                                       params.vco1.pw + lfoValue * params.lfo.pwm * 0.4f);
        const auto pw2 = juce::jlimit (0.05f, 0.95f,
                                       params.vco2.pw + lfoValue * params.lfo.pwm * 0.4f);

        const auto pitchLfo = lfoValue * (params.lfo.pitch * 0.10f + modDepth * 0.05f + aftertouchLfo);

        const auto freq1 = (float) voicedFreq1 * (float) footageRatios[params.vco1.footage]
                             * (float) std::exp2 ((params.vco1.tune
                                                   + pitchLfo
                                                   + params.vco1.autoBend * 2.0f * autoBendValue
                                                   + drift1 / 100.0f) / 12.0f)
                             * crossModRatio;
        const auto freq2 = (float) voicedFreq2 * (float) footageRatios[params.vco2.footage]
                             * (float) std::exp2 ((params.vco2.tune
                                                   + pitchLfo
                                                   + params.vco2.autoBend * 2.0f * autoBendValue
                                                   + (drift2 + variance2) / 100.0f) / 12.0f);

        const auto osc1 = params.vco1.on ? vco1.process (freq1, params.vco1.wave, pw1)
                                             * params.vco1.level
                                         : 0.0f;

        if (params.oscSync && vco1.consumeWrap())
            vco2.reset();

        const auto osc2 = params.vco2.on ? vco2.process (freq2, params.vco2.wave, pw2)
                                             * params.vco2.level
                                         : 0.0f;

        lastOsc2 = osc2;

        subPhase += (double) (freq1 * 0.5f) / sampleRate;

        if (subPhase >= 1.0)
            subPhase -= 1.0;

        const auto sub = (subPhase < 0.5 ? 1.0f : -1.0f) * params.subLevel * 0.5f;

        const auto noise = (noiseRandom.nextFloat() * 2.0f - 1.0f) * params.mix.noise;

        const auto in1 = osc1 * params.mix.vco1ToVcf1
                       + osc2 * params.mix.vco2ToVcf1
                       + sub
                       + noise;
        const auto in2 = osc1 * params.mix.vco1ToVcf2
                       + osc2 * params.mix.vco2ToVcf2
                       + sub
                       + (noiseRandom.nextFloat() * 2.0f - 1.0f) * params.mix.noiseToVcf2;

        const auto filterFmOctaves = params.filterFm * lastOsc2 * 2.0f;

        const auto cutoff1 = params.vcf1.cutoff
                               * std::exp2 (params.vcf1.envAmount
                                                * (params.vcf1.envSource == 0 ? env1 : env2) * 6.0f
                                            + params.vcf1.lfoAmount * lfoValue * 2.0f
                                            + params.vcf1.keyTrack * (playedNote1 - 60.0f) / 12.0f
                                            + brilliance1
                                            + velocityOctaves
                                            + aftertouchOctaves
                                            + filterFmOctaves);
        const auto cutoff2 = params.vcf2.cutoff
                               * std::exp2 (params.vcf2.envAmount
                                                * (params.vcf2.envSource == 0 ? env1 : env2) * 6.0f
                                            + params.vcf2.lfoAmount * lfoValue * 2.0f
                                            + params.vcf2.keyTrack * (playedNote2 - 60.0f) / 12.0f
                                            + brilliance2
                                            + velocityOctaves
                                            + aftertouchOctaves
                                            + filterFmOctaves);

        const auto filtered1 = params.vcf1.on
                                   ? vcf1.process (in1, cutoff1, params.vcf1.resonance,
                                                   params.vcf1.mode, params.vcf1.drive)
                                   : in1;
        const auto filtered2 = params.vcf2.on
                                   ? vcf2.process (in2, cutoff2, params.vcf2.resonance,
                                                   params.vcf2.mode, params.vcf2.drive)
                                   : in2;

        const auto amp1 = params.vca1.on
                              ? (params.vca1.initial
                                 + (1.0f - params.vca1.initial)
                                       * (params.vca1.egSource == 0 ? env1 : env2))
                                    * (1.0f - params.vca1.lfoAmount * (0.5f + 0.5f * lfoValue))
                                    * params.vca1.level * velocityGain
                              : 0.0f;
        const auto amp2 = params.vca2.on
                              ? (params.vca2.initial
                                 + (1.0f - params.vca2.initial)
                                       * (params.vca2.egSource == 0 ? env1 : env2))
                                    * (1.0f - params.vca2.lfoAmount * (0.5f + 0.5f * lfoValue))
                                    * params.vca2.level * velocityGain
                              : 0.0f;

        const auto vca1Signal = filtered1 * amp1;
        const auto vca2Signal = filtered2 * amp2;

        const auto scopeIndex = scopePos & (scopeSize - 1);
        scopeData[(size_t) ScopeTap::vco1][scopeIndex] = osc1;
        scopeData[(size_t) ScopeTap::vco2][scopeIndex] = osc2;
        scopeData[(size_t) ScopeTap::vcf1][scopeIndex] = filtered1;
        scopeData[(size_t) ScopeTap::vcf2][scopeIndex] = filtered2;
        scopeData[(size_t) ScopeTap::vca1][scopeIndex] = vca1Signal;
        scopeData[(size_t) ScopeTap::vca2][scopeIndex] = vca2Signal;
        ++scopePos;

        const auto mixOut = (vca1Signal + vca2Signal) * params.masterVolume * 0.5f;

        meterSum1 += (double) vca1Signal * vca1Signal;
        meterSum2 += (double) vca2Signal * vca2Signal;
        ++meterSamples;

        // Output stage: unity slope at low level, tames resonant peaks instead of clipping.
        const auto output = std::tanh (mixOut);

        for (int channel = 0; channel < numChannels; ++channel)
            channels[channel][startSample + i] = output;
    }
}

void Engine::handleMidi (const juce::MidiMessage& message) noexcept
{
    if (message.isNoteOn())
    {
        noteOn (message.getNoteNumber(), message.getFloatVelocity());
    }
    else if (message.isNoteOff())
    {
        noteOff (message.getNoteNumber());
    }
    else if (message.isPitchWheel())
    {
        midiPitchBend = (float) message.getPitchWheelValue() / 8192.0f - 1.0f;
    }
    else if (message.isController() && message.getControllerNumber() == 1)
    {
        midiModWheel = (float) message.getControllerValue() / 127.0f;
    }
    else if (message.isChannelPressure())
    {
        aftertouch = (float) message.getChannelPressureValue() / 127.0f;
    }
    else if (message.isAftertouch())
    {
        aftertouch = (float) message.getAfterTouchValue() / 127.0f;
    }
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        allNotesOff();
    }
}

void Engine::noteOn (int note, float newVelocity) noexcept
{
    if (note < 0 || note > 127)
        return;

    heldOrder.erase (std::remove (heldOrder.begin(), heldOrder.end(), note), heldOrder.end());
    heldOrder.push_back (note);
    held[note] = true;

    velocity = juce::jlimit (0.0f, 1.0f, newVelocity);

    shapedVelocity = params.velocityCurve == 1 ? velocity * velocity
                     : params.velocityCurve == 2 ? std::sqrt (velocity)
                                                 : velocity;

    const auto wasGate1 = gate1;
    const auto wasGate2 = gate2;

    updateAssignments();

    if (! wasGate1 && gate1)
        eg1.noteOn();

    if (! wasGate2 && gate2)
        eg2.noteOn();

    if ((! wasGate1 && gate1) || (! wasGate2 && gate2))
    {
        autoBendValue = 1.0f;

        if (params.lfo.retrig)
            lfo.reset();
    }
}

void Engine::noteOff (int note) noexcept
{
    if (note < 0 || note > 127)
        return;

    heldOrder.erase (std::remove (heldOrder.begin(), heldOrder.end(), note), heldOrder.end());
    held[note] = false;

    const auto wasGate1 = gate1;
    const auto wasGate2 = gate2;

    updateAssignments();

    if (wasGate1 && ! gate1)
        eg1.noteOff();

    if (wasGate2 && ! gate2)
        eg2.noteOff();
}

void Engine::allNotesOff() noexcept
{
    heldOrder.clear();
    std::fill (std::begin (held), std::end (held), false);

    gate1 = false;
    gate2 = false;
    note1 = -1;
    note2 = -1;

    eg1.noteOff();
    eg2.noteOff();
}

int Engine::selectNote() const noexcept
{
    if (heldOrder.empty())
        return -1;

    switch (params.notePriority)
    {
        case 1:  return *std::min_element (heldOrder.begin(), heldOrder.end());
        case 2:  return *std::max_element (heldOrder.begin(), heldOrder.end());
        default: return heldOrder.back();
    }
}

void Engine::updateAssignments() noexcept
{
    const auto shift = params.octaveShift * 12 + params.transpose;

    int first = -1;
    int second = -1;

    if (! heldOrder.empty())
    {
        if (params.voiceMode == 0)
        {
            // Mono: both channels track the same note.
            first = second = selectNote();
        }
        else
        {
            // Duo: each channel takes one note, ordered by the priority setting.
            std::vector<int> ordered (heldOrder);

            switch (params.notePriority)
            {
                case 1:  std::sort (ordered.begin(), ordered.end()); break;
                case 2:  std::sort (ordered.begin(), ordered.end(), [] (int a, int b) { return a > b; }); break;
                default: break; // LAST: oldest note stays on channel 1
            }

            first = ordered[0];
            second = ordered.size() > 1 ? ordered[1] : ordered[0];
        }
    }

    note1 = first;
    note2 = second;
    gate1 = first >= 0;
    gate2 = second >= 0;

    if (first >= 0)
    {
        const auto played = first + shift;
        playedNote1 = (float) played;
        targetFreq1 = 440.0 * std::exp2 ((played - 69.0) / 12.0);
    }

    if (second >= 0)
    {
        const auto played = second + shift;
        playedNote2 = (float) played;
        targetFreq2 = 440.0 * std::exp2 ((played - 69.0) / 12.0);
    }
}

} // namespace type55
