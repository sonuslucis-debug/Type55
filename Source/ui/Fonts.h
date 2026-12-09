#pragma once

#include <juce_graphics/juce_graphics.h>

#include "BinaryData.h"

namespace type55::ui
{

inline juce::Typeface::Ptr montserrat()
{
    static juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::Montserrat_ttf, BinaryData::Montserrat_ttfSize);

    return typeface;
}

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (montserrat())
                           .withHeight (height)
                           .withStyle (bold ? "Bold" : "Regular"));
}

inline float textWidth (const juce::Font& typeface, const juce::String& text)
{
    juce::GlyphArrangement arrangement;
    arrangement.addLineOfText (typeface, text, 0.0f, 0.0f);

    return arrangement.getBoundingBox (0, -1, true).getWidth();
}

} // namespace type55::ui
