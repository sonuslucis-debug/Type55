#include "TuningManager.h"

namespace
{
    constexpr const char* centsProperty = "scalaCents";
    constexpr const char* nameProperty = "scalaName";
}

TuningManager::TuningManager (juce::AudioProcessorValueTreeState& stateToUse)
    : state (stateToUse)
{
    restoreFromState();
}

juce::Result TuningManager::parseScala (const juce::File& file,
                                        std::vector<float>& cents,
                                        juce::String& name)
{
    cents.clear();
    name.clear();

    if (! file.existsAsFile())
        return juce::Result::fail ("File not found");

    juce::StringArray lines;
    lines.addLines (file.loadFileAsString());

    // Strip comments and blank lines.
    juce::StringArray content;

    for (const auto& line : lines)
    {
        const auto trimmed = line.trim();

        if (trimmed.isEmpty() || trimmed.startsWithChar ('!'))
            continue;

        content.add (trimmed);
    }

    if (content.size() < 3)
        return juce::Result::fail ("Not a Scala file");

    name = content[0];

    const auto count = content[1].getIntValue();

    if (count <= 0 || count > 64)
        return juce::Result::fail ("Unsupported scale size");

    if (content.size() < count + 2)
        return juce::Result::fail ("Truncated Scala file");

    for (int i = 0; i < count; ++i)
    {
        const auto entry = content[2 + i].trim();

        if (entry.containsChar ('/'))
        {
            const auto numerator = entry.upToFirstOccurrenceOf ("/", false, false).getDoubleValue();
            const auto denominator = entry.fromFirstOccurrenceOf ("/", false, false).getDoubleValue();

            if (numerator <= 0.0 || denominator <= 0.0)
                return juce::Result::fail ("Bad ratio in Scala file");

            cents.push_back ((float) (1200.0 * std::log2 (numerator / denominator)));
        }
        else if (entry.containsChar ('.'))
        {
            cents.push_back ((float) entry.getDoubleValue());
        }
        else
        {
            const auto ratio = entry.getDoubleValue();

            if (ratio <= 0.0)
                return juce::Result::fail ("Bad entry in Scala file");

            cents.push_back ((float) (1200.0 * std::log2 (ratio)));
        }
    }

    if (cents.empty())
        return juce::Result::fail ("Empty scale");

    return juce::Result::ok();
}

bool TuningManager::loadScalaFile (const juce::File& file)
{
    std::vector<float> parsed;
    juce::String parsedName;

    if (parseScala (file, parsed, parsedName).failed())
        return false;

    scaleCents = parsed;
    scaleName = parsedName.isNotEmpty() ? parsedName : file.getFileNameWithoutExtension();

    saveToState();
    return true;
}

void TuningManager::restoreFromState()
{
    scaleCents.clear();
    scaleName = state.state.getProperty (nameProperty).toString();

    const auto stored = state.state.getProperty (centsProperty).toString();

    if (stored.isNotEmpty())
    {
        juce::StringArray tokens;
        tokens.addTokens (stored, ",", "");

        for (const auto& token : tokens)
            if (token.trim().isNotEmpty())
                scaleCents.push_back (token.getFloatValue());
    }
}

void TuningManager::saveToState()
{
    juce::StringArray tokens;

    for (const auto value : scaleCents)
        tokens.add (juce::String (value, 4));

    state.state.setProperty (centsProperty, tokens.joinIntoString (","), nullptr);
    state.state.setProperty (nameProperty, scaleName, nullptr);
}

void TuningManager::fill (type55::Params& params) const
{
    params.scalaCount = juce::jmin ((int) scaleCents.size(), (int) params.scalaCents.size());

    for (int i = 0; i < params.scalaCount; ++i)
        params.scalaCents[(size_t) i] = scaleCents[(size_t) i];
}
