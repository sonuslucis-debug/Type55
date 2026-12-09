#pragma once

#include <juce_graphics/juce_graphics.h>

/*
    Colour tokens from docs/Type55-Layout-Spec.md section 6.

    No component may hard-code a colour: everything comes from here.
*/

namespace Palette
{
    // Materials
    inline const juce::Colour chassis       { 0xff191a1c };
    inline const juce::Colour chassisBlack  { 0xff000000 };
    inline const juce::Colour faceTop       { 0xffdad7cf };
    inline const juce::Colour faceMid       { 0xffcbc8bf };
    inline const juce::Colour faceBottom    { 0xffd4d1c8 };
    inline const juce::Colour line          { 0xffa8a398 };
    inline const juce::Colour ink           { 0xff26282b };
    inline const juce::Colour legend        { 0xff3d3f41 };
    inline const juce::Colour legendMuted   { 0xff6b6d6f };
    inline const juce::Colour sub           { 0xff56585b };
    inline const juce::Colour title         { 0xff2f3134 };
    inline const juce::Colour oxblood       { 0xff7a2c28 };
    inline const juce::Colour amber         { 0xffdfa044 };

    // Section accents
    inline const juce::Colour accentVco     { 0xff5d7f6f };
    inline const juce::Colour accentMixer   { 0xff4f7472 };
    inline const juce::Colour accentVcf     { 0xff5f748c };
    inline const juce::Colour accentVca     { 0xff6b7787 };
    inline const juce::Colour accentEg      { 0xff96794f };
    inline const juce::Colour accentLfo     { 0xff94705f };
    inline const juce::Colour accentPerf    { 0xff7a2c28 };

    // Components
    inline const juce::Colour knobTop       { 0xff505356 };
    inline const juce::Colour knobMid       { 0xff2d2f32 };
    inline const juce::Colour knobBottom    { 0xff1a1b1d };
    inline const juce::Colour knobPointer   { 0xffe9e4d6 };
    inline const juce::Colour faderCapTop   { 0xffddd7c9 };
    inline const juce::Colour faderCapMid   { 0xff948e82 };
    inline const juce::Colour faderCapLow   { 0xff726d63 };
    inline const juce::Colour faderSlot     { 0xff1d1e20 };
    inline const juce::Colour meterBezel    { 0xff1b1c1e };
    inline const juce::Colour meterFaceTop  { 0xfffffdf2 };
    inline const juce::Colour meterFaceLow  { 0xffdccdb0 };
    inline const juce::Colour meterRed      { 0xff8c332c };
    inline const juce::Colour meterInk      { 0xff332f27 };
    inline const juce::Colour programWindow { 0xff0f1011 };
}
