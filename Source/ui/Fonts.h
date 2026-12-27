#pragma once

#include <juce_graphics/juce_graphics.h>

#include "BinaryData.h"

namespace type55::ui
{

inline juce::Typeface::Ptr montserrat (bool bold = false)
{
    static auto medium = juce::Typeface::createSystemTypefaceFor (
        BinaryData::MontserratMedium_ttf, BinaryData::MontserratMedium_ttfSize);

    static auto semiBold = juce::Typeface::createSystemTypefaceFor (
        BinaryData::MontserratSemiBold_ttf, BinaryData::MontserratSemiBold_ttfSize);

    return bold ? semiBold : medium;
}

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (montserrat (bold)).withHeight (height));
}

inline float textWidth (const juce::Font& typeface, const juce::String& text)
{
    juce::GlyphArrangement arrangement;
    arrangement.addLineOfText (typeface, text, 0.0f, 0.0f);

    return arrangement.getBoundingBox (0, -1, true).getWidth();
}

/*  Keeps the full font height while condensing the glyphs slightly if a label
    would otherwise be clipped by a narrow switch segment or button. */
inline juce::Font fittedFont (const juce::Font& font, const juce::String& text,
                              float maxWidth, float minHorizontalScale = 0.72f)
{
    const auto naturalWidth = textWidth (font, text);

    if (naturalWidth <= maxWidth || naturalWidth <= 0.0f)
        return font;

    return font.withHorizontalScale (juce::jmax (minHorizontalScale, maxWidth / naturalWidth));
}

} // namespace type55::ui
