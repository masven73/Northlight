#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Presets/PresetManager.h"

//==============================================================================
// The preset bar in the editor's header:  [<] [ preset menu ] [>]  [Save] [Delete]
//
// None of its parts take keyboard focus, so the computer keyboard keeps playing notes.
// Its dialogs are shown over the editor, and onDialogClosed is called when one closes
// (the editor uses it to give the keyboard focus back).
class PresetBar : public juce::Component
{
public:
    explicit PresetBar (PresetManager&);

    static constexpr int preferredWidth  = 28 + 6 + 200 + 6 + 28 + 3 * 6 + 62 + 6 + 62;
    static constexpr int preferredHeight = 26;

    // Re-reads the preset list and selection
    void refresh();

    // Call regularly: the host can change the preset too (program change, loading a project)
    void refreshIfChanged();

    std::function<void()> onDialogClosed;

    void resized() override;

private:
    void savePresetClicked();
    void savePreset (const juce::String& name);
    void deletePresetClicked();
    void showMessage (const juce::String& title, const juce::String& message);
    void dialogClosed();
    juce::Component* getDialogParent();

    PresetManager& presets;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::TextButton saveButton { "Save" }, deleteButton { "Delete" };

    juce::String shownPresetName;                    // to notice preset changes from the host
    std::unique_ptr<juce::AlertWindow> nameDialog;   // "Save preset" name prompt
    juce::ScopedMessageBox messageBox;               // confirm/info boxes, closed with the bar

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
};
