#include "Keyboard.h"
#include "Palette.h"

namespace
{
    bool isBlackNote (int note) noexcept
    {
        const auto pc = note % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }

    juce::String noteName (int note)
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return juce::String (names[note % 12]) + juce::String (note / 12 - 1);
    }
}

Keyboard::Keyboard (juce::MidiKeyboardState& stateToUse)
    : state (stateToUse)
{
    setInterceptsMouseClicks (true, false);
    setOpaque (false);
    state.addListener (this);
}

Keyboard::~Keyboard()
{
    state.removeListener (this);
}

void Keyboard::resized()
{
    rebuildKeys();
}

void Keyboard::rebuildKeys()
{
    keys.clear();

    const auto area = getLocalBounds().toFloat();
    constexpr int whiteCount = 21;
    const auto whiteWidth = area.getWidth() / (float) whiteCount;
    const auto blackWidth = whiteWidth * 0.56f;
    const auto blackHeight = area.getHeight() * 0.62f;

    int whiteIndex = 0;

    for (int note = lowestNote; note <= highestNote; ++note)
    {
        if (! isBlackNote (note))
        {
            const juce::Rectangle<float> r (area.getX() + (float) whiteIndex * whiteWidth,
                                            area.getY(), whiteWidth, area.getHeight());
            keys.push_back ({ r, note, false });
            ++whiteIndex;
        }
        else
        {
            const juce::Rectangle<float> r (area.getX() + (float) whiteIndex * whiteWidth - blackWidth * 0.5f,
                                            area.getY(), blackWidth, blackHeight);
            keys.push_back ({ r, note, true });
        }
    }
}

void Keyboard::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();

    g.setColour (juce::Colour (0xff1c1d20));
    g.fillRoundedRectangle (area, 3.0f);

    // White keys first, then black on top.
    for (const auto& key : keys)
    {
        if (key.black)
            continue;

        const auto pressed = state.isNoteOnForChannels (0xffff, key.note);

        juce::ColourGradient gradient (juce::Colour (0xfff5f1e4), 0.0f, key.bounds.getY(),
                                       juce::Colour (0xffddd5c3), 0.0f, key.bounds.getBottom(),
                                       false);

        if (pressed)
            gradient = juce::ColourGradient (juce::Colour (0xffd8cbb8), 0.0f, key.bounds.getY(),
                                             juce::Colour (0xffbfae97), 0.0f, key.bounds.getBottom(),
                                             false);

        g.setGradientFill (gradient);
        g.fillRect (key.bounds.reduced (0.6f, 0.0f));

        g.setColour (juce::Colour (0x33211f1b));
        g.drawVerticalLine ((int) key.bounds.getRight(), key.bounds.getY(), key.bounds.getBottom());
    }

    for (const auto& key : keys)
    {
        if (! key.black)
            continue;

        const auto pressed = state.isNoteOnForChannels (0xffff, key.note);

        juce::ColourGradient gradient (juce::Colour (0xff3d3f42), 0.0f, key.bounds.getY(),
                                       juce::Colour (0xff0b0c0d), 0.0f, key.bounds.getBottom(),
                                       false);

        if (pressed)
            gradient = juce::ColourGradient (juce::Colour (0xff7a2c28), 0.0f, key.bounds.getY(),
                                             juce::Colour (0xff3a1513), 0.0f, key.bounds.getBottom(),
                                             false);

        g.setGradientFill (gradient);
        g.fillRoundedRectangle (key.bounds.reduced (0.4f), 2.0f);

        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawHorizontalLine ((int) (key.bounds.getBottom() - 4.0f),
                              key.bounds.getX() + 3.0f, key.bounds.getRight() - 3.0f);
    }

    // Octave marks on the C keys.
    g.setColour (juce::Colour (0x8856544e));
    g.setFont (juce::Font (juce::FontOptions (9.0f)));

    for (const auto& key : keys)
        if (! key.black && key.note % 12 == 0)
            g.drawText (noteName (key.note),
                        key.bounds.withTop (key.bounds.getBottom() - 14.0f).reduced (2.0f, 0.0f),
                        juce::Justification::centred, false);
}

int Keyboard::noteAt (juce::Point<float> position) const
{
    for (const auto& key : keys)
        if (key.black && key.bounds.contains (position))
            return key.note;

    for (const auto& key : keys)
        if (! key.black && key.bounds.contains (position))
            return key.note;

    return -1;
}

void Keyboard::mouseDown (const juce::MouseEvent& event)
{
    mouseNote = noteAt (event.position);

    if (mouseNote >= 0)
        state.noteOn (1, mouseNote, 0.8f);
}

void Keyboard::mouseDrag (const juce::MouseEvent& event)
{
    const auto note = noteAt (event.position);

    if (note == mouseNote)
        return;

    if (mouseNote >= 0)
        state.noteOff (1, mouseNote, 0.0f);

    mouseNote = note;

    if (mouseNote >= 0)
        state.noteOn (1, mouseNote, 0.8f);
}

void Keyboard::mouseUp (const juce::MouseEvent&)
{
    if (mouseNote >= 0)
        state.noteOff (1, mouseNote, 0.0f);

    mouseNote = -1;
}

void Keyboard::handleNoteOn (juce::MidiKeyboardState*, int, int, float)
{
    repaint();
}

void Keyboard::handleNoteOff (juce::MidiKeyboardState*, int, int, float)
{
    repaint();
}
