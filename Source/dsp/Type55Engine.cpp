#include "Type55Engine.h"

namespace type55
{

void Engine::prepare (double newSampleRate, int maximumBlockSize, int numOutputChannels)
{
    sampleRate     = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    blockSize      = juce::jmax (1, maximumBlockSize);
    outputChannels = juce::jmax (1, numOutputChannels);

    reset();
}

void Engine::reset()
{
    // Nothing to reset until the voice exists.
}

void Engine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) noexcept
{
    // Phase 1 emits silence while keeping the note plumbing in place.
    midi.clear();

    for (int channel = 0; channel < juce::jmin (outputChannels, buffer.getNumChannels()); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());
}

} // namespace type55
