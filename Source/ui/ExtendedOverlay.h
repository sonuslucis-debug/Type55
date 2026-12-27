#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Controls.h"

class Type55AudioProcessor;

/*
    A framed group of label/control rows inside the Extended dialog.
*/
class OverlayGroup final : public juce::Component
{
public:
    OverlayGroup (const juce::String& groupTitle, juce::Colour accentColour,
                  const juce::String& stateText = {});

    void addRow (const juce::String& label, juce::Component* control, int controlWidth);

    // Dims and disables every control in the group (Vintage mode).
    void setControlsEnabled (bool enabled);

    void paint (juce::Graphics&) override;
    void resized() override;

    int getPreferredHeight() const;

private:
    struct Row
    {
        juce::String label;
        juce::Component* control = nullptr;
        int width = 90;
    };

    juce::String title;
    juce::String state;
    juce::Colour accent;
    std::vector<Row> rows;
    juce::OwnedArray<juce::Component> controls;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OverlayGroup)
};

/*
    The Extended panel: a styled overlay above the faceplate. Settings apply live and the
    panel is dismissed with Esc, the close key, the footer key or a click on the scrim.
*/
class ExtendedOverlay final : public juce::Component
{
public:
    explicit ExtendedOverlay (Type55AudioProcessor&);
    ~ExtendedOverlay() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    void open();
    void close();
    void setVintageMode (bool vintageOn);

private:
    juce::Rectangle<float> dialogBounds() const;
    juce::Rectangle<float> faceBounds() const;
    void chooseScala();

    Type55AudioProcessor& processorRef;

    MetalButton closeKey { juce::String::fromUTF8 ("\xc3\x97"), 18.0f };
    MetalButton footerClose { "CLOSE" };

    std::unique_ptr<juce::FileChooser> scalaChooser;
    std::unique_ptr<ParamToggle> vintageToggle;
    bool vintageOn = true;

    juce::OwnedArray<OverlayGroup> groups;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ExtendedOverlay)
};
