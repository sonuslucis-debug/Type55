#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../midi/MidiLearnManager.h"

/*
    Shared right-click menu for every parameter control.
*/
inline void showMidiLearnMenu (juce::Component& owner, MidiLearnManager& manager,
                               const juce::String& parameterID)
{
    juce::PopupMenu menu;

    const auto learningThis = manager.isLearning()
                                && manager.getLearningParameter() == parameterID;

    menu.addItem (1, learningThis ? "Waiting for a controller..." : "MIDI Learn");

    if (manager.hasMapping (parameterID))
        menu.addItem (2, "Clear Mapping (" + manager.getMappingDescription (parameterID) + ")");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&owner),
                        [&manager, parameterID] (int result)
                        {
                            if (result == 1)
                                manager.startLearning (parameterID);
                            else if (result == 2)
                                manager.clearMapping (parameterID);
                        });
}
