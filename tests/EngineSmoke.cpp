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

    std::printf ("\n%s\n", failures == 0 ? "ALL CHECKS PASSED" : "CHECKS FAILED");
    return failures == 0 ? 0 : 1;
}
