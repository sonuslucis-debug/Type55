#include "PluginProcessor.h"
#include "PluginEditor.h"

Type55AudioProcessor::Type55AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout Type55AudioProcessor::createParameterLayout()
{
    // Phase 2 adds the faceplate parameters using the stable IDs in HANDOVER.md section 6.4.
    return {};
}

void Type55AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void Type55AudioProcessor::releaseResources()
{
    engine.reset();
}

bool Type55AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    // A synthesiser has no audio input buses.
    return layouts.getMainInputChannelSet().isDisabled();
}

void Type55AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numInputChannels  = getTotalNumInputChannels();
    const auto numOutputChannels = getTotalNumOutputChannels();

    for (auto channel = numInputChannels; channel < numOutputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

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
            apvts.replaceState (juce::ValueTree::fromXml (*state));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Type55AudioProcessor();
}
