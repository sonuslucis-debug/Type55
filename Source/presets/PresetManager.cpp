#include "PresetManager.h"

namespace
{
    struct FactoryParam
    {
        const char* id;
        float value;
    };

    struct FactoryPreset
    {
        const char* name;
        const char* category;
        std::vector<FactoryParam> params;
    };

    // Values are in parameter units (Hz, seconds, 0-1), not normalised.
    const std::vector<FactoryPreset>& factoryPresets()
    {
        static const std::vector<FactoryPreset> presets
        {
            { "Init Patch", "Init", {} },

            { "Rubber Bass", "Bass",
              { { "vco1_wave", 1.0f }, { "vco1_footage", 1.0f }, { "vco1_level", 0.9f },
                { "vco2_wave", 2.0f }, { "vco2_footage", 0.0f }, { "vco2_level", 0.5f },
                { "vcf1_cutoff", 320.0f }, { "vcf1_resonance", 0.35f }, { "vcf1_envAmount", 0.55f },
                { "vcf1_drive", 0.35f },
                { "eg1_attack", 0.003f }, { "eg1_decay", 0.28f }, { "eg1_sustain", 0.15f },
                { "eg1_release", 0.18f } } },

            { "Brass Swell", "Pad",
              { { "vco1_wave", 1.0f }, { "vco2_wave", 1.0f }, { "vco2_tune", 0.07f },
                { "vco1_level", 0.8f }, { "vco2_level", 0.8f },
                { "vcf1_cutoff", 700.0f }, { "vcf1_resonance", 0.25f }, { "vcf1_envAmount", 0.7f },
                { "eg1_attack", 0.35f }, { "eg1_decay", 0.8f }, { "eg1_sustain", 0.7f },
                { "eg1_release", 0.9f },
                { "lfo_rate", 4.5f }, { "lfo_pitch", 0.12f } } },

            { "Glass Lead", "Lead",
              { { "vco1_wave", 2.0f }, { "vco1_pw", 0.35f }, { "vco1_level", 0.85f },
                { "vco2_wave", 1.0f }, { "vco2_tune", 0.12f }, { "vco2_level", 0.45f },
                { "vcf1_cutoff", 2600.0f }, { "vcf1_resonance", 0.45f }, { "vcf1_envAmount", 0.35f },
                { "vcf1_keyTrack", 0.6f },
                { "eg1_attack", 0.004f }, { "eg1_decay", 0.4f }, { "eg1_sustain", 0.55f },
                { "eg1_release", 0.35f },
                { "global_glide", 0.08f } } },

            { "Sub Drone", "Drone",
              { { "vco1_wave", 1.0f }, { "vco1_footage", 0.0f }, { "vco1_level", 0.6f },
                { "osc_subLevel", 0.7f },
                { "vcf1_cutoff", 420.0f }, { "vcf1_resonance", 0.2f },
                { "vca1_initial", 0.35f },
                { "lfo_rate", 0.25f }, { "lfo_filter", 0.25f } } },

            { "Noise Sweep", "FX",
              { { "mix_noise", 0.8f }, { "mix_vco1ToVcf1", 0.15f },
                { "vcf1_cutoff", 900.0f }, { "vcf1_resonance", 0.6f }, { "vcf1_envAmount", 0.5f },
                { "vcf1_lfoAmount", 0.35f },
                { "lfo_rate", 0.6f }, { "lfo_filter", 0.6f },
                { "eg1_attack", 0.6f }, { "eg1_decay", 1.2f }, { "eg1_sustain", 0.4f },
                { "eg1_release", 1.0f } } }
        };

        return presets;
    }

    juce::String codeFor (bool factory, int index)
    {
        return (factory ? "A" : "U") + juce::String (index + 1).paddedLeft ('0', 2);
    }
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& stateToUse)
    : state (stateToUse)
{
    refresh();
}

juce::File PresetManager::getUserFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Type 55")
        .getChildFile ("Patches");
}

juce::RangedAudioParameter* PresetManager::findParameter (const juce::String& id) const
{
    return state.getParameter (id);
}

void PresetManager::refresh()
{
    entries.clear();

    const auto& factory = factoryPresets();

    for (int i = 0; i < (int) factory.size(); ++i)
        entries.push_back ({ codeFor (true, i), factory[(size_t) i].name,
                             factory[(size_t) i].category, true, {}, i });

    const auto folder = getUserFolder();

    if (folder.isDirectory())
    {
        auto files = folder.findChildFiles (juce::File::findFiles, false, "*.t55p;*.t55p.json");
        files.sort();

        for (int i = 0; i < files.size(); ++i)
        {
            juce::String name = files[i].getFileNameWithoutExtension().upToFirstOccurrenceOf (".", false, false);

            if (auto parsed = juce::JSON::parse (files[i].loadFileAsString()))
                if (auto* root = parsed.getDynamicObject())
                    if (auto* meta = root->getProperty ("meta").getDynamicObject())
                        name = meta->getProperty ("name").toString();

            entries.push_back ({ codeFor (false, i), name, "User", false, files[i], -1 });
        }
    }

    currentIndex = juce::jlimit (0, juce::jmax (0, (int) entries.size() - 1), currentIndex);

    // Keep the display in step with a restored host session.
    const auto storedName = state.state.getProperty ("presetName").toString();

    if (storedName.isNotEmpty())
        for (int i = 0; i < (int) entries.size(); ++i)
            if (entries[(size_t) i].name == storedName)
                currentIndex = i;
}

void PresetManager::applyInit()
{
    for (auto* parameter : state.processor.getParameters())
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
}

void PresetManager::applyFactory (int factoryIndex)
{
    const auto& factory = factoryPresets();

    if (factoryIndex < 0 || factoryIndex >= (int) factory.size())
        return;

    applyInit();

    for (const auto& setting : factory[(size_t) factoryIndex].params)
    {
        if (auto* parameter = findParameter (setting.id))
        {
            const auto normalised = parameter->getNormalisableRange().convertTo0to1 (setting.value);
            parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
        }
    }
}

void PresetManager::applyParameters (const juce::var& root)
{
    if (auto* object = root.getDynamicObject())
        if (auto* parameters = object->getProperty ("parameters").getDynamicObject())
            for (const auto& property : parameters->getProperties())
                if (auto* parameter = findParameter (property.name.toString()))
                    parameter->setValueNotifyingHost (
                        juce::jlimit (0.0f, 1.0f, (float) property.value));
}

void PresetManager::applyPresetObject (const juce::var& root)
{
    applyParameters (root);
}

bool PresetManager::load (int index)
{
    if (index < 0 || index >= (int) entries.size())
        return false;

    const auto& entry = entries[(size_t) index];

    if (entry.factory)
    {
        applyFactory (entry.factoryIndex);
    }
    else
    {
        const auto parsed = juce::JSON::parse (entry.file.loadFileAsString());

        if (parsed.isVoid())
            return false;

        applyPresetObject (parsed);
    }

    currentIndex = index;
    state.state.setProperty ("presetName", entry.name, nullptr);

    return true;
}

bool PresetManager::loadRelative (int delta)
{
    if (entries.empty())
        return false;

    const auto count = (int) entries.size();
    const auto next = ((currentIndex + delta) % count + count) % count;

    return load (next);
}

bool PresetManager::isUserPreset (int index) const
{
    return index >= 0 && index < (int) entries.size() && ! entries[(size_t) index].factory;
}

bool PresetManager::renameUserPreset (int index, const juce::String& newName)
{
    if (! isUserPreset (index))
        return false;

    const auto trimmed = newName.trim();

    if (trimmed.isEmpty())
        return false;

    const auto& entry = entries[(size_t) index];
    auto parsed = juce::JSON::parse (entry.file.loadFileAsString());

    if (parsed.isVoid())
        return false;

    if (auto* root = parsed.getDynamicObject())
        if (auto* meta = root->getProperty ("meta").getDynamicObject())
            meta->setProperty ("name", trimmed);

    const auto folder = getUserFolder();
    const auto target = folder.getChildFile (juce::File::createLegalFileName (trimmed) + ".t55p");

    if (! target.replaceWithText (juce::JSON::toString (parsed, true)))
        return false;

    if (target != entry.file)
        entry.file.deleteFile();

    refresh();

    for (int i = 0; i < (int) entries.size(); ++i)
        if (entries[(size_t) i].file == target)
            currentIndex = i;

    state.state.setProperty ("presetName", trimmed, nullptr);
    return true;
}

bool PresetManager::deleteUserPreset (int index)
{
    if (! isUserPreset (index))
        return false;

    if (! entries[(size_t) index].file.deleteFile())
        return false;

    refresh();
    currentIndex = juce::jlimit (0, juce::jmax (0, (int) entries.size() - 1), currentIndex);
    state.state.setProperty ("presetName", getCurrentName(), nullptr);

    return true;
}

juce::var PresetManager::makePresetObject (const juce::String& name,
                                           const juce::String& category) const
{
    auto* root = new juce::DynamicObject();
    root->setProperty ("format", "Type55Preset");
    root->setProperty ("formatVersion", 1);
    root->setProperty ("engineVersion", "0.1.0");

    auto* meta = new juce::DynamicObject();
    meta->setProperty ("name", name);
    meta->setProperty ("author", juce::SystemStats::getFullUserName());
    meta->setProperty ("category", category);
    root->setProperty ("meta", juce::var (meta));

    auto* parameters = new juce::DynamicObject();

    for (auto* parameter : state.processor.getParameters())
        if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
            parameters->setProperty (withID->paramID, (double) parameter->getValue());

    root->setProperty ("parameters", juce::var (parameters));

    return juce::var (root);
}

juce::File PresetManager::uniqueFileFor (const juce::String& name) const
{
    const auto folder = getUserFolder();
    const auto base = juce::File::createLegalFileName (name);

    auto candidate = folder.getChildFile (base + ".t55p");
    int suffix = 2;

    while (candidate.existsAsFile())
        candidate = folder.getChildFile (base + " " + juce::String (suffix++) + ".t55p");

    return candidate;
}

bool PresetManager::saveUserPreset (const juce::String& name)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return false;

    const auto folder = getUserFolder();

    if (! folder.createDirectory())
        return false;

    const auto file = uniqueFileFor (trimmed);
    const auto json = juce::JSON::toString (makePresetObject (trimmed, "User"), true);

    if (! file.replaceWithText (json))
        return false;

    refresh();

    for (int i = 0; i < (int) entries.size(); ++i)
        if (! entries[(size_t) i].factory && entries[(size_t) i].file == file)
        {
            currentIndex = i;
            state.state.setProperty ("presetName", entries[(size_t) i].name, nullptr);
            return true;
        }

    return true;
}

bool PresetManager::exportPreset (const juce::File& file)
{
    if (file == juce::File())
        return false;

    auto target = file;

    if (! target.hasFileExtension ("t55p"))
        target = target.withFileExtension ("t55p");

    return target.replaceWithText (
        juce::JSON::toString (makePresetObject (getCurrentName(), "Exported"), true));
}

bool PresetManager::importPreset (const juce::File& file)
{
    const auto parsed = juce::JSON::parse (file.loadFileAsString());

    if (parsed.isVoid())
        return false;

    applyPresetObject (parsed);

    juce::String name = file.getFileNameWithoutExtension().upToFirstOccurrenceOf (".", false, false);

    if (auto* root = parsed.getDynamicObject())
        if (auto* meta = root->getProperty ("meta").getDynamicObject())
            name = meta->getProperty ("name").toString();

    const auto folder = getUserFolder();

    if (folder.createDirectory())
    {
        const auto target = uniqueFileFor (name);
        target.replaceWithText (juce::JSON::toString (parsed, true));
        refresh();
    }

    state.state.setProperty ("presetName", name, nullptr);
    return true;
}

bool PresetManager::exportBank (const juce::File& file)
{
    if (file == juce::File())
        return false;

    auto target = file;

    if (! target.hasFileExtension ("t55b"))
        target = target.withFileExtension ("t55b");

    juce::Array<juce::var> presets;

    for (const auto& entry : entries)
        if (! entry.factory)
        {
            const auto parsed = juce::JSON::parse (entry.file.loadFileAsString());

            if (! parsed.isVoid())
                presets.add (parsed);
        }

    // Never write an empty bank: fall back to the current patch.
    if (presets.isEmpty())
        presets.add (makePresetObject (getCurrentName(), "Exported"));

    auto* root = new juce::DynamicObject();
    root->setProperty ("format", "Type55Bank");
    root->setProperty ("formatVersion", 1);
    root->setProperty ("presets", juce::var (presets));

    return target.replaceWithText (juce::JSON::toString (juce::var (root), true));
}

bool PresetManager::importBank (const juce::File& file)
{
    const auto parsed = juce::JSON::parse (file.loadFileAsString());

    if (parsed.isVoid())
        return false;

    auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return false;

    const auto presetsVar = root->getProperty ("presets");

    if (! presetsVar.isArray())
        return false;

    const auto folder = getUserFolder();

    if (! folder.createDirectory())
        return false;

    int imported = 0;

    for (const auto& preset : *presetsVar.getArray())
    {
        if (! preset.isObject())
            continue;

        juce::String name = "Imported";

        if (auto* meta = preset.getDynamicObject()->getProperty ("meta").getDynamicObject())
            name = meta->getProperty ("name").toString();

        const auto target = uniqueFileFor (name);

        if (target.replaceWithText (juce::JSON::toString (preset, true)))
            ++imported;
    }

    refresh();
    return imported > 0;
}

juce::String PresetManager::getCurrentCode() const
{
    if (entries.empty())
        return "A01";

    return entries[(size_t) juce::jlimit (0, (int) entries.size() - 1, currentIndex)].code;
}

juce::String PresetManager::getCurrentName() const
{
    if (entries.empty())
        return "INIT PATCH";

    return entries[(size_t) juce::jlimit (0, (int) entries.size() - 1, currentIndex)].name;
}
