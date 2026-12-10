#include "Type55Engine.h"

#include <algorithm>

namespace type55
{

void Engine::prepare (double newSampleRate, int maximumBlockSize, int numOutputChannels)
{
    baseSampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    blockSize      = juce::jmax (1, maximumBlockSize);
    outputChannels = juce::jmax (1, numOutputChannels);

    oversampleFactor = 1;
    sampleRate = baseSampleRate;

    renderBuffer.setSize (2, blockSize * 8, false, true, true);

    for (auto& channel : decimator)
        for (auto& stage : channel)
            stage.setLowPass (baseSampleRate, (float) (baseSampleRate * 0.45), 0.7071f);

    vco1.prepare (sampleRate);
    vco2.prepare (sampleRate);
    vcf1.prepare (sampleRate);
    vcf2.prepare (sampleRate);
    eg1.prepare (sampleRate);
    eg2.prepare (sampleRate);
    lfo.prepare (sampleRate);

    for (auto& voice : polyVoices)
        voice.prepare (sampleRate);

    reset();
}

void Engine::updateInternalRate() noexcept
{
    sampleRate = baseSampleRate * (double) oversampleFactor;

    vco1.prepare (sampleRate);
    vco2.prepare (sampleRate);
    vcf1.prepare (sampleRate);
    vcf2.prepare (sampleRate);
    eg1.prepare (sampleRate);
    eg2.prepare (sampleRate);
    lfo.prepare (sampleRate);

    for (auto& voice : polyVoices)
        voice.prepare (sampleRate);

    for (auto& channel : decimator)
        for (auto& stage : channel)
            stage.reset();
}

//------------------------------------------------------------------------------------------
void Engine::PolyVoice::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

    vco1.prepare (sampleRate);
    vco2.prepare (sampleRate);
    vcf1.prepare (sampleRate);
    vcf2.prepare (sampleRate);
    eg1.prepare (sampleRate);
    eg2.prepare (sampleRate);

    autoBendCoef = (float) (1.0 - std::exp (-1.0 / (0.15 * sampleRate)));
    driftRate1 = juce::MathConstants<double>::twoPi * 0.07 / sampleRate;
    driftRate2 = juce::MathConstants<double>::twoPi * 0.11 / sampleRate;

    reset();
}

void Engine::PolyVoice::reset()
{
    vco1.reset();
    vco2.reset();
    vcf1.reset();
    vcf2.reset();
    eg1.reset();
    eg2.reset();

    note = -1;
    active = false;
    currentFreq = targetFreq = 440.0;
    subPhase = driftPhase1 = driftPhase2 = 0.0;
    autoBendValue = 0.0f;
    velocity = shapedVelocity = 1.0f;
}

void Engine::PolyVoice::start (int midiNote, float vel, const Params& params,
                               double, double frequency)
{
    note = midiNote;
    active = true;

    velocity = juce::jlimit (0.0f, 1.0f, vel);
    shapedVelocity = params.velocityCurve == 1 ? velocity * velocity
                     : params.velocityCurve == 2 ? std::sqrt (velocity)
                                                 : velocity;

    currentFreq = targetFreq = frequency;
    autoBendValue = 1.0f;
    subPhase = 0.0;

    vco1.reset();
    vco2.reset();
    vcf1.reset();
    vcf2.reset();
    eg1.reset();
    eg2.reset();
    eg1.noteOn();
    eg2.noteOn();
}

void Engine::PolyVoice::release()
{
    eg1.noteOff();
    eg2.noteOff();
}

Engine::PolyVoice::Outputs Engine::PolyVoice::render (const Params& params, float lfoValue,
                                                      float bendRatio, float masterTuneRatio,
                                                      float modDepth, float glideCoef,
                                                      juce::Random& noiseRandom)
{
    Outputs out;

    currentFreq += (targetFreq - currentFreq) * glideCoef;

    const auto env1 = eg1.process();
    const auto env2 = eg2.process();

    if (isFinished())
    {
        active = false;
        return out;
    }

    autoBendValue *= (1.0f - autoBendCoef);

    const auto drift1 = (float) std::sin (driftPhase1) * params.drift * 9.0f;
    const auto drift2 = (float) std::sin (driftPhase2) * params.drift * 9.0f;
    const auto variance2 = params.variance * 7.0f;

    driftPhase1 += driftRate1;
    driftPhase2 += driftRate2;

    const auto voicedFreq = currentFreq * bendRatio * masterTuneRatio;

    const auto pw1 = juce::jlimit (0.05f, 0.95f, params.vco1.pw + lfoValue * params.lfo.pwm * 0.4f);
    const auto pw2 = juce::jlimit (0.05f, 0.95f, params.vco2.pw + lfoValue * params.lfo.pwm * 0.4f);

    const auto pitchLfo = lfoValue * (params.lfo.pitch * 0.10f + modDepth * 0.05f);

    const auto freq1 = (float) voicedFreq * (float) footageRatios[params.vco1.footage]
                         * (float) std::exp2 ((params.vco1.tune
                                               + pitchLfo
                                               + params.vco1.autoBend * 2.0f * autoBendValue
                                               + drift1 / 100.0f) / 12.0f);
    const auto freq2 = (float) voicedFreq * (float) footageRatios[params.vco2.footage]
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

    subPhase += (double) (freq1 * 0.5f) / sampleRate;

    if (subPhase >= 1.0)
        subPhase -= 1.0;

    const auto sub = (subPhase < 0.5 ? 1.0f : -1.0f) * params.subLevel * 0.5f;

    const auto noise = (noiseRandom.nextFloat() * 2.0f - 1.0f) * params.mix.noise;

    const auto in1 = osc1 * params.mix.vco1ToVcf1
                   + osc2 * params.mix.vco2ToVcf1
                   + sub + noise;
    const auto in2 = osc1 * params.mix.vco1ToVcf2
                   + osc2 * params.mix.vco2ToVcf2
                   + sub
                   + (noiseRandom.nextFloat() * 2.0f - 1.0f) * params.mix.noiseToVcf2;

    const auto velocityOctaves = params.velocityToVcf * (shapedVelocity - 0.5f) * 4.0f;
    const auto filterFmOctaves = params.filterFm * osc2 * 2.0f;

    const auto cutoff1 = params.vcf1.cutoff
                           * std::exp2 (params.vcf1.envAmount
                                            * (params.vcf1.envSource == 0 ? env1 : env2) * 6.0f
                                        + params.vcf1.lfoAmount * lfoValue * 2.0f
                                        + params.vcf1.keyTrack * (note - 60.0f) / 12.0f
                                        + velocityOctaves + filterFmOctaves);
    const auto cutoff2 = params.vcf2.cutoff
                           * std::exp2 (params.vcf2.envAmount
                                            * (params.vcf2.envSource == 0 ? env1 : env2) * 6.0f
                                        + params.vcf2.lfoAmount * lfoValue * 2.0f
                                        + params.vcf2.keyTrack * (note - 60.0f) / 12.0f
                                        + velocityOctaves + filterFmOctaves);

    const auto filtered1 = params.vcf1.on
                               ? vcf1.process (in1, cutoff1, params.vcf1.resonance,
                                               params.vcf1.mode, params.vcf1.drive)
                               : in1;
    const auto filtered2 = params.vcf2.on
                               ? vcf2.process (in2, cutoff2, params.vcf2.resonance,
                                               params.vcf2.mode, params.vcf2.drive)
                               : in2;

    const auto velocityGain = 1.0f - params.velocityToVca + params.velocityToVca * shapedVelocity;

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

    out.vco1 = osc1;
    out.vco2 = osc2;
    out.vcf1 = filtered1;
    out.vcf2 = filtered2;
    out.vca1 = filtered1 * amp1;
    out.vca2 = filtered2 * amp2;

    return out;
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
    sustainedNotes.clear();
    sustainPedal = false;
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

    for (auto& voice : polyVoices)
        voice.reset();
}

void Engine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) noexcept
{
    const auto numSamples  = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    const auto factor = 1 << juce::jlimit (0, 3, params.quality);

    if (factor != oversampleFactor)
    {
        oversampleFactor = factor;
        updateInternalRate();
    }

    const auto total = numSamples * oversampleFactor;

    if (renderBuffer.getNumSamples() < total)
        renderBuffer.setSize (2, total, false, false, true);

    auto* left  = renderBuffer.getWritePointer (0);
    auto* right = renderBuffer.getWritePointer (1);

    if (note1 >= 0 || note2 >= 0)
        updateAssignments();

    int position = 0;

    for (const auto metadata : midi)
    {
        const auto eventPosition = juce::jlimit (0, numSamples, metadata.samplePosition)
                                     * oversampleFactor;

        if (eventPosition > position)
        {
            render (left, right, position, eventPosition - position);
            position = eventPosition;
        }

        handleMidi (metadata.getMessage());
    }

    if (position < total)
        render (left, right, position, total - position);

    // Decimate to the host rate and write the output.
    meterSum1 = 0.0;
    meterSum2 = 0.0;
    meterSamples = 0;

    auto* out0 = buffer.getWritePointer (0);
    auto* out1 = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    int outputIndex = 0;

    for (int i = 0; i < total; ++i)
    {
        auto a = left[i];
        auto b = right[i];

        if (oversampleFactor > 1)
        {
            a = decimator[0][1].process (decimator[0][0].process (a));
            b = decimator[1][1].process (decimator[1][0].process (b));
        }

        if ((i % oversampleFactor) != oversampleFactor - 1)
            continue;

        if (outputIndex >= numSamples)
            break;

        const auto mix = std::tanh ((a + b) * params.masterVolume * 0.5f);

        out0[outputIndex] = mix;

        if (out1 != nullptr)
            out1[outputIndex] = mix;

        meterSum1 += (double) a * a;
        meterSum2 += (double) b * b;
        ++meterSamples;
        ++outputIndex;
    }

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

void Engine::render (float* channel1, float* channel2, int startSample, int numSamples) noexcept
{
    eg1.set (params.eg1.attack, params.eg1.decay, params.eg1.sustain, params.eg1.release,
             params.eg1.range5x, params.eg1.bend);
    eg2.set (params.eg2.attack, params.eg2.decay, params.eg2.sustain, params.eg2.release,
             params.eg2.range5x, params.eg2.bend);

    const auto masterTuneRatio = (float) std::exp2 (params.masterTuneCents / 1200.0f);
    const auto bend = juce::jlimit (-1.0f, 1.0f, params.pitchWheel + midiPitchBend);
    const auto bendRatio = (float) std::exp2 (bend * params.pitchBendRange / 12.0f);
    const auto glideCoefLocal = params.glideSeconds <= 0.001f
                                    ? 1.0f
                                    : (float) (1.0 - std::exp (-1.0 / (params.glideSeconds * sampleRate)));
    const auto autoBendLocal = (float) (1.0 - std::exp (-1.0 / (0.15 * sampleRate)));

    const auto modDepth = juce::jmax (params.modWheel, midiModWheel);

    if (params.voiceMode == 2)
    {
        renderPolySegment (channel1, channel2, startSample, numSamples, bendRatio,
                           masterTuneRatio, modDepth, glideCoefLocal);
        return;
    }

    const auto lfoRate = effectiveLfoRate();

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

        const auto lfoValue = lfo.process (params.lfo.wave, lfoRate);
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

        if ((scopeCounter++ % oversampleFactor) == 0)
        {
            const auto scopeIndex = scopePos & (scopeSize - 1);
            scopeData[(size_t) ScopeTap::vco1][scopeIndex] = osc1;
            scopeData[(size_t) ScopeTap::vco2][scopeIndex] = osc2;
            scopeData[(size_t) ScopeTap::vcf1][scopeIndex] = filtered1;
            scopeData[(size_t) ScopeTap::vcf2][scopeIndex] = filtered2;
            scopeData[(size_t) ScopeTap::vca1][scopeIndex] = vca1Signal;
            scopeData[(size_t) ScopeTap::vca2][scopeIndex] = vca2Signal;
            ++scopePos;
        }

        channel1[startSample + i] = vca1Signal;
        channel2[startSample + i] = vca2Signal;
    }
}

void Engine::polyNoteOn (int note, float newVelocity) noexcept
{
    const auto count = juce::jlimit (1, maxPolyVoices, params.polyVoiceCount);

    PolyVoice* target = nullptr;

    for (int i = 0; i < count; ++i)
        if (polyVoices[(size_t) i].active && polyVoices[(size_t) i].note == note)
        {
            target = &polyVoices[(size_t) i];
            break;
        }

    if (target == nullptr)
        for (int i = 0; i < count; ++i)
            if (! polyVoices[(size_t) i].active)
            {
                target = &polyVoices[(size_t) i];
                break;
            }

    if (target == nullptr)
    {
        target = &polyVoices[0];

        for (int i = 1; i < count; ++i)
            if (polyVoices[(size_t) i].age < target->age)
                target = &polyVoices[(size_t) i];
    }

    const auto shift = params.octaveShift * 12 + params.transpose;
    const auto frequency = frequencyForNote (note + shift);

    target->start (note, newVelocity, params, sampleRate, frequency);
    target->age = ++voiceAgeCounter;

    if (params.lfo.retrig)
        lfo.reset();
}

void Engine::polyNoteOff (int note) noexcept
{
    const auto count = juce::jlimit (1, maxPolyVoices, params.polyVoiceCount);

    for (int i = 0; i < count; ++i)
    {
        auto& voice = polyVoices[(size_t) i];

        if (voice.active && voice.note == note)
            voice.release();
    }
}

void Engine::renderPolySegment (float* channel1, float* channel2, int startSample,
                                int numSamples, float bendRatio, float masterTuneRatio,
                                float modDepth, float glideCoefLocal) noexcept
{
    const auto count = juce::jlimit (1, maxPolyVoices, params.polyVoiceCount);
    const auto lfoRate = effectiveLfoRate();

    for (int i = 0; i < count; ++i)
    {
        auto& voice = polyVoices[(size_t) i];
        voice.eg1.set (params.eg1.attack, params.eg1.decay, params.eg1.sustain,
                       params.eg1.release, params.eg1.range5x, params.eg1.bend);
        voice.eg2.set (params.eg2.attack, params.eg2.decay, params.eg2.sustain,
                       params.eg2.release, params.eg2.range5x, params.eg2.bend);
    }

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto lfoValue = lfo.process (params.lfo.wave, lfoRate);

        PolyVoice::Outputs sum;

        for (int i = 0; i < count; ++i)
        {
            auto& voice = polyVoices[(size_t) i];

            if (! voice.active)
                continue;

            const auto out = voice.render (params, lfoValue, bendRatio, masterTuneRatio,
                                           modDepth, glideCoefLocal, noiseRandom);

            sum.vco1 += out.vco1;
            sum.vco2 += out.vco2;
            sum.vcf1 += out.vcf1;
            sum.vcf2 += out.vcf2;
            sum.vca1 += out.vca1;
            sum.vca2 += out.vca2;
        }

        if ((scopeCounter++ % oversampleFactor) == 0)
        {
            const auto scopeIndex = scopePos & (scopeSize - 1);
            scopeData[(size_t) ScopeTap::vco1][scopeIndex] = sum.vco1;
            scopeData[(size_t) ScopeTap::vco2][scopeIndex] = sum.vco2;
            scopeData[(size_t) ScopeTap::vcf1][scopeIndex] = sum.vcf1;
            scopeData[(size_t) ScopeTap::vcf2][scopeIndex] = sum.vcf2;
            scopeData[(size_t) ScopeTap::vca1][scopeIndex] = sum.vca1;
            scopeData[(size_t) ScopeTap::vca2][scopeIndex] = sum.vca2;
            ++scopePos;
        }

        channel1[startSample + sample] = sum.vca1;
        channel2[startSample + sample] = sum.vca2;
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
    else if (message.isController() && message.getControllerNumber() == 64)
    {
        const auto down = message.getControllerValue() >= 64;

        if (down != sustainPedal)
        {
            sustainPedal = down;

            if (! down)
                releaseSustained();
        }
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

    sustainedNotes.erase (std::remove (sustainedNotes.begin(), sustainedNotes.end(), note),
                          sustainedNotes.end());

    if (params.voiceMode == 2)
    {
        polyNoteOn (note, newVelocity);
        return;
    }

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

    // Sustain pedal holds the note until it is released.
    if (sustainPedal)
    {
        if (std::find (sustainedNotes.begin(), sustainedNotes.end(), note) == sustainedNotes.end())
            sustainedNotes.push_back (note);

        return;
    }

    releaseNote (note);
}

void Engine::releaseSustained() noexcept
{
    const auto notes = sustainedNotes;
    sustainedNotes.clear();

    for (const auto note : notes)
        releaseNote (note);
}

void Engine::releaseNote (int note) noexcept
{
    if (note < 0 || note > 127)
        return;

    if (params.voiceMode == 2)
    {
        polyNoteOff (note);
        return;
    }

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
    sustainedNotes.clear();
    std::fill (std::begin (held), std::end (held), false);

    gate1 = false;
    gate2 = false;
    note1 = -1;
    note2 = -1;

    eg1.noteOff();
    eg2.noteOff();

    for (auto& voice : polyVoices)
        if (voice.active)
            voice.release();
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

double Engine::frequencyForNote (int midiNote) const noexcept
{
    if (params.tuningMode == 0)
        return 440.0 * std::exp2 ((midiNote - 69) / 12.0);

    const auto rootNote = 60 + juce::jlimit (0, 11, params.tuningRoot);
    const auto rootFreq = 440.0 * std::exp2 ((rootNote - 69) / 12.0);

    const auto scaleSize = params.tuningMode == 2 && params.scalaCount > 0
                               ? params.scalaCount : 12;

    int steps = midiNote - rootNote;
    int octave = steps / scaleSize;
    int degree = steps % scaleSize;

    if (degree < 0)
    {
        degree += scaleSize;
        --octave;
    }

    double cents = 0.0;

    if (params.tuningMode == 1)
    {
        static const double just[12] =
        {
            0.0, 111.73, 203.91, 315.64, 386.31, 498.04,
            590.22, 701.96, 813.69, 884.36, 1017.60, 1088.27
        };

        cents = just[juce::jlimit (0, 11, degree)];
    }
    else if (params.scalaCount > 0)
    {
        const auto period = (double) params.scalaCents[(size_t) (params.scalaCount - 1)];

        // Scala lists the degrees above the 1/1; degree 0 is the root itself.
        cents = degree == 0 ? 0.0
                            : (double) params.scalaCents[(size_t) (degree - 1)];

        cents += (double) octave * (period > 0.0 ? period : 1200.0);
        return rootFreq * std::exp2 (cents / 1200.0);
    }

    cents += (double) octave * 1200.0;

    return rootFreq * std::exp2 (cents / 1200.0);
}

float Engine::effectiveLfoRate() const noexcept
{
    if (! params.lfo.sync)
        return params.lfo.rate;

    // Musical divisions, slow to fast, in beats per LFO cycle.
    static const float beatsPerCycle[] = { 8.0f, 4.0f, 2.0f, 1.0f,
                                           0.5f, 0.25f, 0.125f, 0.0625f };

    const auto index = juce::jlimit (0, 7,
                                     (int) (juce::jlimit (0.0f, 1.0f, params.lfoRateNorm) * 8.0f));
    const auto bpm = params.bpm > 1.0f ? params.bpm : 120.0f;

    return (bpm / 60.0f) / beatsPerCycle[index];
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
        targetFreq1 = frequencyForNote (played);
    }

    if (second >= 0)
    {
        const auto played = second + shift;
        playedNote2 = (float) played;
        targetFreq2 = frequencyForNote (played);
    }
}

} // namespace type55
