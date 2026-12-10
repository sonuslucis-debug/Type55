#include "PresetDisplay.h"

#include "../PluginProcessor.h"
#include "Fonts.h"
#include "Palette.h"

namespace
{
    constexpr int saveItem = 1000;
    constexpr int importPresetItem = 1001;
    constexpr int exportPresetItem = 1002;
    constexpr int importBankItem = 1003;
    constexpr int exportBankItem = 1004;
    constexpr int renameItem = 1005;
    constexpr int deleteItem = 1006;
}

PresetDisplay::PresetDisplay (Type55AudioProcessor& processorToUse)
    : processorRef (processorToUse)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    processorRef.getPresetManager().refresh();
}

void PresetDisplay::refresh()
{
    processorRef.getPresetManager().refresh();
    repaint();
}

void PresetDisplay::paint (juce::Graphics& g)
{
    const auto window = getLocalBounds().toFloat();

    juce::ColourGradient glass (juce::Colour (0xff1e1f21), 0.0f, window.getY(),
                                juce::Colour (0xff0f1011), 0.0f, window.getBottom(), false);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (window, 2.0f);

    g.setColour (juce::Colour (0xff3a3b3d));
    g.drawRoundedRectangle (window.reduced (0.5f), 2.0f, 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (window.reduced (2.5f), 1.5f, 1.0f);

    auto& manager = processorRef.getPresetManager();

    g.setColour (Palette::amber);
    g.setFont (type55::ui::font (17.0f, true));
    g.drawText (manager.getCurrentCode(), window.withTrimmedTop (5.0f).withHeight (22.0f),
                juce::Justification::centred, false);

    g.setColour (Palette::amber.withAlpha (0.75f));
    g.setFont (type55::ui::font (6.8f, true));
    g.drawText (manager.getCurrentName().toUpperCase(),
                window.withTrimmedTop (28.0f).withHeight (12.0f),
                juce::Justification::centred, false);
}

void PresetDisplay::mouseDown (const juce::MouseEvent&)
{
    showMenu();
}

void PresetDisplay::showMenu()
{
    auto& manager = processorRef.getPresetManager();
    manager.refresh();

    juce::PopupMenu menu;
    menu.addSectionHeader ("FACTORY");

    const auto& entries = manager.getEntries();
    int userCount = 0;

    for (int i = 0; i < (int) entries.size(); ++i)
    {
        const auto& entry = entries[(size_t) i];

        if (entry.factory)
            menu.addItem (i + 1, entry.code + "   " + entry.name, true,
                          i == manager.getCurrentIndex());
        else
            ++userCount;
    }

    menu.addSectionHeader ("USER");

    if (userCount == 0)
        menu.addItem (-1, "No user patches yet", false);
    else
        for (int i = 0; i < (int) entries.size(); ++i)
        {
            const auto& entry = entries[(size_t) i];

            if (! entry.factory)
                menu.addItem (i + 1, entry.code + "   " + entry.name, true,
                              i == manager.getCurrentIndex());
        }

    menu.addSeparator();

    if (manager.isUserPreset (manager.getCurrentIndex()))
    {
        menu.addItem (renameItem, "Rename...");
        menu.addItem (deleteItem, "Delete...");
        menu.addSeparator();
    }

    menu.addItem (saveItem, "Save As...");
    menu.addSeparator();
    menu.addItem (importPresetItem, "Import Preset...");
    menu.addItem (exportPresetItem, "Export Preset...");
    menu.addItem (importBankItem, "Import Bank...");
    menu.addItem (exportBankItem, "Export Bank...");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                            .withMinimumWidth (getWidth()),
                        [this] (int result)
                        {
                            if (result <= 0)
                                return;

                            if (result == saveItem)
                            {
                                showSaveDialog();
                                return;
                            }

                            if (result == renameItem)
                            {
                                showRenameDialog();
                                return;
                            }

                            if (result == deleteItem)
                            {
                                showDeleteDialog();
                                return;
                            }

                            if (result == importPresetItem)
                            {
                                chooseFile (false, false);
                                return;
                            }

                            if (result == exportPresetItem)
                            {
                                chooseFile (true, false);
                                return;
                            }

                            if (result == importBankItem)
                            {
                                chooseFile (false, true);
                                return;
                            }

                            if (result == exportBankItem)
                            {
                                chooseFile (true, true);
                                return;
                            }

                            processorRef.getPresetManager().load (result - 1);
                            repaint();
                        });
}

void PresetDisplay::showSaveDialog()
{
    auto* window = new juce::AlertWindow ("Save Preset",
                                          "Name for this patch:",
                                          juce::MessageBoxIconType::NoIcon);
    window->addTextEditor ("name", processorRef.getPresetManager().getCurrentName());
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    window->enterModalState (true,
                             juce::ModalCallbackFunction::create ([this, window] (int result)
                             {
                                 if (result == 1)
                                 {
                                     processorRef.getPresetManager().saveUserPreset (
                                         window->getTextEditorContents ("name"));
                                     repaint();
                                 }

                                 delete window;
                             }),
                             false);
}

void PresetDisplay::showRenameDialog()
{
    auto& manager = processorRef.getPresetManager();
    const auto index = manager.getCurrentIndex();

    auto* window = new juce::AlertWindow ("Rename Preset", "New name:",
                                          juce::MessageBoxIconType::NoIcon);
    window->addTextEditor ("name", manager.getCurrentName());
    window->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    window->enterModalState (true,
                             juce::ModalCallbackFunction::create ([this, window, index] (int result)
                             {
                                 if (result == 1)
                                 {
                                     processorRef.getPresetManager().renameUserPreset (
                                         index, window->getTextEditorContents ("name"));
                                     repaint();
                                 }

                                 delete window;
                             }),
                             false);
}

void PresetDisplay::showDeleteDialog()
{
    auto& manager = processorRef.getPresetManager();
    const auto index = manager.getCurrentIndex();
    const auto name = manager.getCurrentName();

    auto* window = new juce::AlertWindow ("Delete Preset",
                                          "Delete \"" + name + "\"? This cannot be undone.",
                                          juce::MessageBoxIconType::WarningIcon);
    window->addButton ("Delete", 1);
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    window->enterModalState (true,
                             juce::ModalCallbackFunction::create ([this, window, index] (int result)
                             {
                                 if (result == 1)
                                 {
                                     processorRef.getPresetManager().deleteUserPreset (index);
                                     repaint();
                                 }

                                 delete window;
                             }),
                             false);
}

void PresetDisplay::chooseFile (bool saving, bool bank)
{
    const auto folder = PresetManager::getUserFolder();

    const auto defaultName = bank ? "Type 55 Bank.t55b"
                                  : juce::File::createLegalFileName (
                                        processorRef.getPresetManager().getCurrentName())
                                        + ".t55p";

    chooser = std::make_unique<juce::FileChooser> (
        bank ? (saving ? "Export bank" : "Import bank")
             : (saving ? "Export preset" : "Import preset"),
        folder.getChildFile (defaultName),
        bank ? "*.t55b;*.t55bank.json" : "*.t55p;*.t55p.json");

    const auto browserFlags = saving ? juce::FileBrowserComponent::saveMode
                                        | juce::FileBrowserComponent::canSelectFiles
                                        | juce::FileBrowserComponent::warnAboutOverwriting
                                  : juce::FileBrowserComponent::openMode
                                        | juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync (browserFlags, [this, saving, bank] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();

        if (file == juce::File())
            return;

        auto& manager = processorRef.getPresetManager();

        if (saving)
            bank ? (void) manager.exportBank (file)
                 : (void) manager.exportPreset (file);
        else
            bank ? (void) manager.importBank (file)
                 : (void) manager.importPreset (file);

        repaint();
    });
}
