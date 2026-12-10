#include "MidiLearnManager.h"

namespace
{
    constexpr const char* learnNodeName = "MIDILEARN";
}

MidiLearnManager::MidiLearnManager (juce::AudioProcessorValueTreeState& stateToUse)
    : state (stateToUse)
{
    restoreFromState();
}

void MidiLearnManager::startLearning (const juce::String& parameterID)
{
    learning = parameterID;
}

void MidiLearnManager::cancelLearning()
{
    learning.clear();
}

void MidiLearnManager::handleController (int controllerNumber, int midiChannel, int value)
{
    const auto normalised = juce::jlimit (0.0f, 1.0f, (float) value / 127.0f);

    if (learning.isNotEmpty())
    {
        // Bind (or rebind) the parameter being learned.
        mappings.erase (std::remove_if (mappings.begin(), mappings.end(),
                                        [this] (const Mapping& m) { return m.parameterID == learning; }),
                        mappings.end());

        mappings.push_back ({ learning, controllerNumber, midiChannel });
        learning.clear();
        saveToState();
    }

    for (const auto& mapping : mappings)
    {
        const auto channelMatches = mapping.midiChannel == 0 || mapping.midiChannel == midiChannel;

        if (mapping.controllerNumber == controllerNumber && channelMatches)
            if (auto* parameter = state.getParameter (mapping.parameterID))
                parameter->setValueNotifyingHost (normalised);
    }
}

bool MidiLearnManager::hasMapping (const juce::String& parameterID) const
{
    return std::any_of (mappings.begin(), mappings.end(),
                        [&parameterID] (const Mapping& m) { return m.parameterID == parameterID; });
}

juce::String MidiLearnManager::getMappingDescription (const juce::String& parameterID) const
{
    for (const auto& mapping : mappings)
        if (mapping.parameterID == parameterID)
            return "CC " + juce::String (mapping.controllerNumber)
                     + " ch " + juce::String (mapping.midiChannel);

    return {};
}

void MidiLearnManager::clearMapping (const juce::String& parameterID)
{
    mappings.erase (std::remove_if (mappings.begin(), mappings.end(),
                                    [&parameterID] (const Mapping& m)
                                    { return m.parameterID == parameterID; }),
                    mappings.end());

    saveToState();
}

void MidiLearnManager::restoreFromState()
{
    mappings.clear();

    const auto node = state.state.getChildWithName (learnNodeName);

    if (node.isValid())
    {
        for (int i = 0; i < node.getNumChildren(); ++i)
        {
            const auto child = node.getChild (i);

            Mapping mapping;
            mapping.parameterID = child.getProperty ("parameter").toString();
            mapping.controllerNumber = (int) child.getProperty ("cc");
            mapping.midiChannel = (int) child.getProperty ("channel", 1);

            if (mapping.parameterID.isNotEmpty())
                mappings.push_back (mapping);
        }
    }
}

void MidiLearnManager::saveToState()
{
    auto node = state.state.getOrCreateChildWithName (learnNodeName, nullptr);
    node.removeAllChildren (nullptr);

    for (const auto& mapping : mappings)
    {
        juce::ValueTree child ("MAP");
        child.setProperty ("parameter", mapping.parameterID, nullptr);
        child.setProperty ("cc", mapping.controllerNumber, nullptr);
        child.setProperty ("channel", mapping.midiChannel, nullptr);
        node.appendChild (child, nullptr);
    }
}
