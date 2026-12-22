#include "GUI/PresetBar.h"
#include "Presets/FactoryPresets.h"

namespace
{
    constexpr int arrowW = 28, boxW = 200, buttonW = 62, spacing = 6;

    static_assert (PresetBar::preferredWidth == arrowW + spacing + boxW + spacing + arrowW + 3 * spacing + buttonW + spacing + buttonW,
                   "preferredWidth must match the layout in resized()");
}

PresetBar::PresetBar (PresetManager& manager)
    : presets (manager)
{
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.setTextWhenNothingSelected ("(no preset)");
    presetBox.onChange = [this]
    {
        if (const auto id = presetBox.getSelectedId(); id == openFolderId)
        {
            openPresetFolder();
            refresh();   // shows the current preset again
        }
        else if (id > 0)
        {
            presets.loadPreset (id - 1);
            refresh();
        }
    };

    prevButton.onClick   = [this] { presets.loadPreviousPreset(); refresh(); };
    nextButton.onClick   = [this] { presets.loadNextPreset();     refresh(); };
    saveButton.onClick   = [this] { savePresetClicked(); };
    deleteButton.onClick = [this] { deletePresetClicked(); };

    prevButton.setTooltip ("Previous preset");
    nextButton.setTooltip ("Next preset");
    saveButton.setTooltip ("Save the current settings as a user preset");
    deleteButton.setTooltip ("Delete the selected user preset");

    for (juce::Component* c : { (juce::Component*) &presetBox, (juce::Component*) &prevButton, (juce::Component*) &nextButton,
                                (juce::Component*) &saveButton, (juce::Component*) &deleteButton })
    {
        c->setWantsKeyboardFocus (false);
        c->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (c);
    }

    presetBox.addMouseListener (this, false);   // to re-read the preset folder before the menu opens
    refresh();
}

void PresetBar::mouseDown (const juce::MouseEvent& e)
{
    // The ComboBox opens its menu asynchronously after the click, so the list is up to date by then
    // (presets copied into the folder in Explorer/Finder show up without reloading the plugin)
    if (e.eventComponent == &presetBox)
    {
        presets.refreshUserPresets();
        refresh();
    }
}

void PresetBar::openPresetFolder()
{
    const auto folder = presets.getUserPresetFolder();
    if (folder.createDirectory())
        folder.startAsProcess();   // opens it in Explorer, Finder or the Linux file manager
}

void PresetBar::resized()
{
    auto bar = getLocalBounds();
    prevButton.setBounds   (bar.removeFromLeft (arrowW));  bar.removeFromLeft (spacing);
    presetBox.setBounds    (bar.removeFromLeft (boxW));    bar.removeFromLeft (spacing);
    nextButton.setBounds   (bar.removeFromLeft (arrowW));  bar.removeFromLeft (3 * spacing);
    saveButton.setBounds   (bar.removeFromLeft (buttonW)); bar.removeFromLeft (spacing);
    deleteButton.setBounds (bar.removeFromLeft (buttonW));
}

void PresetBar::refresh()
{
    presetBox.clear (juce::dontSendNotification);

    // Init on its own at the top, then one submenu per category, then the user presets.
    // Item ID = preset index + 1 everywhere (the ComboBox finds items inside submenus too).
    const auto current = presets.getCurrentPresetIndex();
    auto* menu = presetBox.getRootMenu();
    juce::PopupMenu categoryMenus[PresetCategory::count];

    menu->addSectionHeader ("Factory");

    for (const auto index : presets.getMenuOrder())
    {
        const auto category = presets.getPresetCategory (index);

        if (category == PresetCategory::init)
            menu->addItem (index + 1, presets.getPresetName (index));
        else if (category > PresetCategory::init)
            categoryMenus[category].addItem (index + 1, presets.getPresetName (index));
    }

    for (int category = PresetCategory::init + 1; category < PresetCategory::count; ++category)
        menu->addSubMenu (PresetCategory::names[category], categoryMenus[category], true, nullptr,
                          category == presets.getPresetCategory (current));   // ticked: holds the current preset

    if (presets.getNumPresets() > presets.getNumFactoryPresets())
    {
        menu->addSectionHeader ("User");
        for (int i = presets.getNumFactoryPresets(); i < presets.getNumPresets(); ++i)
            menu->addItem (i + 1, presets.getPresetName (i));
    }

    menu->addSeparator();
    menu->addItem (openFolderId, "Open Preset Folder");

    if (current >= 0)
        presetBox.setSelectedId (current + 1, juce::dontSendNotification);

    deleteButton.setEnabled (current >= 0 && ! presets.isFactoryPreset (current));
    shownPresetName = presets.getCurrentPresetName();
}

void PresetBar::refreshIfChanged()
{
    if (presets.getCurrentPresetName() != shownPresetName)
        refresh();
}

//==============================================================================
void PresetBar::savePresetClicked()
{
    // Suggest the current name for user presets (to overwrite), nothing for factory ones
    const auto current = presets.getCurrentPresetIndex();
    const auto suggestion = current >= 0 && ! presets.isFactoryPreset (current) ? presets.getCurrentPresetName() : juce::String();

    nameDialog = std::make_unique<juce::AlertWindow> ("Save Preset", "Name:", juce::MessageBoxIconType::NoIcon, getDialogParent());
    nameDialog->addTextEditor ("name", suggestion);
    nameDialog->addButton ("Save",   1, juce::KeyPress (juce::KeyPress::returnKey));
    nameDialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    nameDialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safeThis = SafePointer<PresetBar> (this)] (int result)
        {
            if (safeThis == nullptr)
                return;

            const auto name = safeThis->nameDialog->getTextEditorContents ("name").trim();
            safeThis->nameDialog.reset();

            if (result == 1 && name.isNotEmpty())
                safeThis->savePreset (name);
            else
                safeThis->dialogClosed();
        }));
}

void PresetBar::savePreset (const juce::String& name)
{
    const auto existing = presets.findPreset (juce::File::createLegalFileName (name));

    auto save = [this, name]
    {
        if (presets.saveUserPreset (name))
        {
            refresh();
            dialogClosed();
        }
        else
        {
            showMessage ("Save Preset", "Could not save the preset to\n" + presets.getUserPresetFolder().getFullPathName());
        }
    };

    if (existing < 0)
    {
        save();
    }
    else if (presets.isFactoryPreset (existing))
    {
        showMessage ("Save Preset", "\"" + name + "\" is a factory preset. Please choose another name.");
    }
    else
    {
        messageBox = juce::AlertWindow::showScopedAsync (juce::MessageBoxOptions()
                                                             .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                             .withTitle ("Save Preset")
                                                             .withMessage ("\"" + name + "\" already exists. Replace it?")
                                                             .withButton ("Replace", 1)
                                                             .withButton ("Cancel", 0)
                                                             .withAssociatedComponent (getDialogParent()),
                                                         [this, save] (int result)
                                                         {
                                                             if (result == 1) save();
                                                             else             dialogClosed();
                                                         });
    }
}

void PresetBar::deletePresetClicked()
{
    const auto index = presets.getCurrentPresetIndex();
    if (index < 0 || presets.isFactoryPreset (index))
        return;

    const auto name = presets.getPresetName (index);

    messageBox = juce::AlertWindow::showScopedAsync (juce::MessageBoxOptions()
                                                         .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                         .withTitle ("Delete Preset")
                                                         .withMessage ("Delete \"" + name + "\"? This can't be undone.")
                                                         .withButton ("Delete", 1)
                                                         .withButton ("Cancel", 0)
                                                         .withAssociatedComponent (getDialogParent()),
                                                     [this, index] (int result)
                                                     {
                                                         if (result == 1)
                                                         {
                                                             presets.deleteUserPreset (index);
                                                             refresh();
                                                         }
                                                         dialogClosed();
                                                     });
}

void PresetBar::showMessage (const juce::String& title, const juce::String& message)
{
    messageBox = juce::AlertWindow::showScopedAsync (juce::MessageBoxOptions()
                                                         .withIconType (juce::MessageBoxIconType::WarningIcon)
                                                         .withTitle (title)
                                                         .withMessage (message)
                                                         .withButton ("OK", 0)
                                                         .withAssociatedComponent (getDialogParent()),
                                                     [this] (int) { dialogClosed(); });
}

void PresetBar::dialogClosed()
{
    if (onDialogClosed != nullptr)
        onDialogClosed();
}

// Dialogs are centred over the whole editor, not just this small bar
juce::Component* PresetBar::getDialogParent()
{
    if (auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>())
        return editor;

    return this;
}
