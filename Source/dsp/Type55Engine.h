#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace type55
{

/*
    The instrument engine.

    Phase 1: a silent, correctly-behaving pass-through stage that owns its buffers,
    sample rate and block size so the voice architecture can be dropped in without
    changing the processor. It deliberately has no JUCE GUI dependency and can be
    rendered offline.
*/
class Engine
{
public:
    Engine() = default;

    void prepare (double newSampleRate, int maximumBlockSize, int numOutputChannels);
    void reset();

    // Consumes incoming MIDI (currently ignored) and renders into the buffer.
    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) noexcept;

    double getSampleRate() const noexcept { return sampleRate; }

private:
    double sampleRate        = 44100.0;
    int    blockSize         = 512;
    int    outputChannels    = 2;

    JUCE_LEAK_DETECTOR (Engine)
};

} // namespace type55
