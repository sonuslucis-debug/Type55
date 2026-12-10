#include "dsp/Type55Engine.h"

#include <cmath>
#include <cstdio>

namespace
{
    float rmsOf (const juce::AudioBuffer<float>& buffer)
    {
        double sum = 0.0;
        int count = 0;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            const auto* data = buffer.getReadPointer (channel);

            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                sum += (double) data[i] * data[i];
                ++count;
            }
        }

        return count > 0 ? (float) std::sqrt (sum / count) : 0.0f;
    }

    int failures = 0;

    void check (bool condition, const char* message)
    {
        std::printf ("%s %s\n", condition ? "PASS" : "FAIL", message);

        if (! condition)
            ++failures;
    }
}

int main()
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;

    type55::Engine engine;
    engine.prepare (sampleRate, blockSize, 2);

    type55::Params params;
    engine.setParams (params);

    juce::AudioBuffer<float> buffer (2, blockSize);

    // Silent when idle
    buffer.clear();
    juce::MidiBuffer silence;
    engine.process (buffer, silence);
    check (rmsOf (buffer) < 1.0e-6f, "engine is silent with no notes");

    // Note on produces sound
    juce::MidiBuffer noteOn;
    noteOn.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);

    buffer.clear();
    engine.process (buffer, noteOn);

    float peak = 0.0f;
    for (int i = 0; i < blockSize; ++i)
        peak = juce::jmax (peak, std::abs (buffer.getSample (0, i)));

    check (peak > 0.01f, "note on produces audio");
    std::printf ("     peak = %.3f\n", peak);
    check (peak < 1.5f, "output stays within a sane range");

    // Let the envelope settle and measure a sustained block
    juce::MidiBuffer empty;

    for (int block = 0; block < 40; ++block)
    {
        buffer.clear();
        engine.process (buffer, empty);
    }

    const auto sustainRms = rmsOf (buffer);
    check (sustainRms > 0.005f, "sustain holds while the key is down");

    // Note off releases to silence
    juce::MidiBuffer noteOff;
    noteOff.addEvent (juce::MidiMessage::noteOff (1, 60), 0);

    buffer.clear();
    engine.process (buffer, noteOff);

    float releaseTail = 0.0f;

    for (int block = 0; block < 400; ++block)
    {
        buffer.clear();
        engine.process (buffer, empty);
        releaseTail = rmsOf (buffer);
    }

    check (releaseTail < 1.0e-4f, "release decays to silence");

    // Pitch tracking: compare zero crossings of a low and high note
    auto countCrossings = [&] (int note)
    {
        engine.reset();

        juce::MidiBuffer on;
        on.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);

        buffer.clear();
        engine.process (buffer, on);

        for (int settle = 0; settle < 12; ++settle)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        const auto* data = buffer.getReadPointer (0);
        int crossings = 0;

        for (int i = 1; i < blockSize; ++i)
            if ((data[i - 1] <= 0.0f) != (data[i] <= 0.0f))
                ++crossings;

        return crossings;
    };

    const auto lowCrossings = countCrossings (36);
    const auto highCrossings = countCrossings (72);

    check (highCrossings > lowCrossings, "higher notes run at a higher frequency");

    // Attack time must shape the onset.
    auto onsetRms = [&] (float attackSeconds, int blocks)
    {
        engine.reset();

        type55::Params p;
        p.eg1.attack = attackSeconds;
        engine.setParams (p);

        juce::MidiBuffer on;
        on.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);

        buffer.clear();
        engine.process (buffer, on);

        for (int block = 1; block < blocks; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        return rmsOf (buffer);
    };

    const auto fastAttack = onsetRms (0.002f, 10);
    const auto slowAttack = onsetRms (2.0f, 10);

    check (slowAttack < fastAttack * 0.4f, "attack time shapes the onset");

    // Sustain level must be audible while held.
    auto sustainRmsFor = [&] (float sustain)
    {
        engine.reset();

        type55::Params p;
        p.eg1.attack = 0.005f;
        p.eg1.decay = 0.05f;
        p.eg1.sustain = sustain;
        engine.setParams (p);

        juce::MidiBuffer on;
        on.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        buffer.clear();
        engine.process (buffer, on);

        for (int block = 0; block < 40; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        return rmsOf (buffer);
    };

    check (sustainRmsFor (1.0f) > sustainRmsFor (0.1f) * 2.0f,
           "sustain level changes the held level");

    // VCA INITIAL is a deliberate drone: audible with no note, silent at zero.
    auto droneRms = [&] (float initialLevel)
    {
        engine.reset();

        type55::Params p;
        p.vca1.initial = initialLevel;
        engine.setParams (p);

        for (int block = 0; block < 10; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        return rmsOf (buffer);
    };

    check (droneRms (0.0f) < 1.0e-6f, "no drone when INITIAL is zero");
    check (droneRms (0.4f) > 0.005f, "INITIAL drones without a note");

    // A note-on with velocity 0 must release the voice.
    engine.reset();

    type55::Params releaseParams;
    engine.setParams (releaseParams);

    juce::MidiBuffer press;
    press.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    buffer.clear();
    engine.process (buffer, press);

    juce::MidiBuffer zeroVelocity;
    zeroVelocity.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 0), 0);
    buffer.clear();
    engine.process (buffer, zeroVelocity);

    for (int block = 0; block < 400; ++block)
    {
        buffer.clear();
        engine.process (buffer, empty);
    }

    check (rmsOf (buffer) < 1.0e-4f, "note-on velocity 0 releases the voice");

    // EG bend shapes the decay: faster initial drop, slower tail.
    {
        auto decayRms = [&] (float bend, int blocks)
        {
            engine.reset();

            type55::Params p;
            p.eg1.attack = 0.001f;
            p.eg1.decay = 0.4f;
            p.eg1.sustain = 0.0f;
            p.eg1.bend = bend;
            engine.setParams (p);

            juce::MidiBuffer on;
            on.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            buffer.clear();
            engine.process (buffer, on);

            for (int block = 0; block < blocks; ++block)
            {
                buffer.clear();
                engine.process (buffer, empty);
            }

            return rmsOf (buffer);
        };

        // At ~100 ms the bent curve has dropped further; at ~400 ms it is still decaying.
        check (decayRms (0.9f, 10) < decayRms (0.0f, 10) * 0.9f,
               "EG bend drops faster at the start of decay");
        check (decayRms (0.9f, 113) > decayRms (0.0f, 113) * 1.05f,
               "EG bend leaves a slower tail");
    }

    // LFO tempo sync.
    {
        type55::Params sync;
        sync.lfo.sync = true;
        sync.bpm = 120.0f;
        sync.lfoRateNorm = 0.5f;
        engine.setParams (sync);

        check (std::abs (engine.getEffectiveLfoRate() - 4.0f) < 0.01f,
               "LFO sync follows host tempo");

        sync.lfo.sync = false;
        sync.lfo.rate = 7.0f;
        engine.setParams (sync);

        check (std::abs (engine.getEffectiveLfoRate() - 7.0f) < 0.01f,
               "LFO free rate is unchanged");
    }

    // Sustain pedal holds notes until it is released.
    {
        engine.reset();

        type55::Params sustain;
        engine.setParams (sustain);

        juce::MidiBuffer on;
        on.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        buffer.clear();
        engine.process (buffer, on);

        juce::MidiBuffer pedalDown;
        pedalDown.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        pedalDown.addEvent (juce::MidiMessage::noteOff (1, 60), 1);
        buffer.clear();
        engine.process (buffer, pedalDown);

        for (int block = 0; block < 20; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        check (rmsOf (buffer) > 0.005f, "sustain pedal holds the note");

        juce::MidiBuffer pedalUp;
        pedalUp.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 0);
        buffer.clear();
        engine.process (buffer, pedalUp);

        for (int block = 0; block < 400; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        check (rmsOf (buffer) < 1.0e-4f, "sustain release stops the note");
    }

    // Tuning systems.
    {        type55::Params tuning;
        engine.setParams (tuning);

        check (std::abs (engine.frequencyForNote (64) - 329.63) < 0.5,
               "equal tuning frequency");

        tuning.tuningMode = 1;
        tuning.tuningRoot = 0;
        engine.setParams (tuning);

        check (std::abs (engine.frequencyForNote (64) - 327.03) < 1.0,
               "just intonation frequency");

        tuning.tuningMode = 2;
        tuning.scalaCount = 12;

        for (int i = 0; i < 12; ++i)
            tuning.scalaCents[(size_t) i] = 100.0f * (float) (i + 1);

        tuning.scalaCents[3] = 300.0f; // fourth degree pulled to a neutral third
        engine.setParams (tuning);

        check (std::abs (engine.frequencyForNote (64) - 311.13) < 1.0,
               "scala tuning frequency");
    }

    // Oversampling stays stable and audible.
    {
        engine.reset();

        type55::Params os;
        os.quality = 2; // 4x
        engine.setParams (os);

        juce::MidiBuffer on;
        on.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        buffer.clear();
        engine.process (buffer, on);

        float osPeak = 0.0f;

        for (int block = 0; block < 20; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);

            for (int i = 0; i < blockSize; ++i)
                osPeak = juce::jmax (osPeak, std::abs (buffer.getSample (0, i)));
        }

        check (osPeak > 0.005f && osPeak < 1.5f, "4x oversampling stays audible and bounded");
    }

    // Meters must see each VCA.
    engine.reset();

    type55::Params meterParams;
    engine.setParams (meterParams);

    juce::MidiBuffer meterNote;
    meterNote.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);

    buffer.clear();
    engine.process (buffer, meterNote);

    for (int block = 0; block < 10; ++block)
    {
        buffer.clear();
        engine.process (buffer, empty);
    }

    check (engine.getMeterLevel (0) > 0.001f, "meter 1 sees VCA 1");
    check (engine.getMeterLevel (1) > 0.001f, "meter 2 sees VCA 2");

    // Duo: the two channels take different notes.
    {
        engine.reset();

        type55::Params duo;
        duo.voiceMode = 1;
        engine.setParams (duo);

        juce::MidiBuffer duoNotes;
        duoNotes.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
        duoNotes.addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100), 0);

        buffer.clear();
        engine.process (buffer, duoNotes);

        for (int block = 0; block < 30; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        auto crossingsForTap = [&] (type55::Engine::ScopeTap tap)
        {
            std::array<float, 1024> scope {};
            engine.readScope ((int) tap, scope.data(), (int) scope.size());

            int crossings = 0;

            for (size_t i = 1; i < scope.size(); ++i)
                if ((scope[i - 1] <= 0.0f) != (scope[i] <= 0.0f))
                    ++crossings;

            return crossings;
        };

        const auto lowChannel = crossingsForTap (type55::Engine::ScopeTap::vco1);
        const auto highChannel = crossingsForTap (type55::Engine::ScopeTap::vco2);

        check (highChannel > lowChannel * 2, "duo gives each channel its own note");

        // Releasing one note must leave the other sounding.
        juce::MidiBuffer release;
        release.addEvent (juce::MidiMessage::noteOff (1, 72), 0);
        buffer.clear();
        engine.process (buffer, release);

        for (int block = 0; block < 20; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        check (rmsOf (buffer) > 0.005f, "duo keeps the remaining note sounding");
    }

    // Poly: a chord sounds and releases cleanly.
    {
        engine.reset();

        type55::Params poly;
        poly.voiceMode = 2;
        poly.polyVoiceCount = 4;
        engine.setParams (poly);

        juce::MidiBuffer chord;

        for (const auto note : { 60, 64, 67 })
            chord.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);

        buffer.clear();
        engine.process (buffer, chord);

        for (int block = 0; block < 30; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        check (rmsOf (buffer) > 0.005f, "poly chord sounds");

        juce::MidiBuffer releaseAll;

        for (const auto note : { 60, 64, 67 })
            releaseAll.addEvent (juce::MidiMessage::noteOff (1, note), 0);

        buffer.clear();
        engine.process (buffer, releaseAll);

        for (int block = 0; block < 400; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        check (rmsOf (buffer) < 1.0e-4f, "poly chord releases to silence");
    }

    // Poly with more notes than voices must not crash or go silent.
    {
        engine.reset();

        type55::Params small;
        small.voiceMode = 2;
        small.polyVoiceCount = 2;
        engine.setParams (small);

        juce::MidiBuffer many;

        for (int note = 48; note < 60; ++note)
            many.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);

        buffer.clear();
        engine.process (buffer, many);

        for (int block = 0; block < 20; ++block)
        {
            buffer.clear();
            engine.process (buffer, empty);
        }

        check (rmsOf (buffer) > 0.005f, "poly steals voices without dropping out");
    }

    // Scope taps must carry the same signal.
    {
        std::array<float, 512> scope {};
        engine.readScope ((int) type55::Engine::ScopeTap::vca1, scope.data(), (int) scope.size());

        float scopePeak = 0.0f;

        for (const auto sample : scope)
            scopePeak = juce::jmax (scopePeak, std::abs (sample));

        check (scopePeak > 0.01f, "scope tap carries signal");
    }

    std::printf ("\n%s\n", failures == 0 ? "ALL CHECKS PASSED" : "CHECKS FAILED");
    return failures == 0 ? 0 : 1;
}
