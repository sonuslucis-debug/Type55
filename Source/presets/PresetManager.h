#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/*
    Preset storage, recall, and import/export.

    Factory patches live in code. User patches are versioned JSON files in
    Documents/Type 55/Patches. Parameters are stored by stable ID as normalised values,
    so unknown keys are ignored and missing ones keep their current value.

    Single presets use .t55p.json; banks bundle many presets into .t55bank.json.
*/
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    struct Entry
    {
        juce::String code;       // A01, U01...
        juce::String name;
        juce::String category;
        bool factory = true;
        juce::File file;         // user patches only
        int factoryIndex = -1;
    };

    void refresh();

    const std::vector<Entry>& getEntries() const noexcept { return entries; }

    bool load (int index);
    bool loadRelative (int delta);

    bool isUserPreset (int index) const;
    bool renameUserPreset (int index, const juce::String& newName);
    bool deleteUserPreset (int index);

    // Library save (writes into the user folder).
    bool saveUserPreset (const juce::String& name);

    // File exchange.
    bool exportPreset (const juce::File& file);
    bool importPreset (const juce::File& file);
    bool exportBank (const juce::File& file);
    bool importBank (const juce::File& file);

    int getCurrentIndex() const noexcept { return currentIndex; }
    juce::String getCurrentCode() const;
    juce::String getCurrentName() const;

    static juce::File getUserFolder();

private:
    void applyInit();
    void applyFactory (int factoryIndex);
    void applyPresetObject (const juce::var& root);
    void applyParameters (const juce::var& root);

    juce::var makePresetObject (const juce::String& name, const juce::String& category) const;
    juce::File uniqueFileFor (const juce::String& name) const;

    juce::RangedAudioParameter* findParameter (const juce::String& id) const;

    juce::AudioProcessorValueTreeState& state;
    std::vector<Entry> entries;
    int currentIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
