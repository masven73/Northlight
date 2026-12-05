#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// Drop-down menu with its name above, attached to a choice parameter (the menu for menus
// that Knob is for knobs). The choices come from the parameter, so they always match.
// Without a name it is just the box (e.g. under the oscillator pictures).
class Menu : public juce::Component
{
public:
    Menu (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name = {});

    static constexpr int labelHeight = 18;
    static constexpr int boxHeight   = 24;

    // Label + box, or just the box when there's no name
    int getPreferredHeight() const { return (label.getText().isEmpty() ? 0 : labelHeight) + boxHeight; }

    int getSelectedIndex() const { return box.getSelectedItemIndex(); }

    // Called when the choice changes, by the user or the host (after the parameter has changed)
    std::function<void()> onChange;

    // Shown when hovering over the box
    void setTooltip (const juce::String& text) { box.setTooltip (text); }

    void resized() override;

private:
    juce::Label    label;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Menu)
};
