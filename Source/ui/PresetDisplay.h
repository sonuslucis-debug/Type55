#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

class Type55AudioProcessor;

/*
    The program window in the header: shows the current patch and opens the preset
    browser / file exchange menu when clicked.
*/
class PresetDisplay final : public juce::Component
{
public:
    explicit PresetDisplay (Type55AudioProcessor&);
    ~PresetDisplay() override = default;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    void refresh();

private:
    void showMenu();
    void showSaveDialog();
    void showRenameDialog();
    void showDeleteDialog();
    void chooseFile (bool saving, bool bank);

    Type55AudioProcessor& processorRef;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetDisplay)
};
