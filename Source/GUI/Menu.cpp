#include "GUI/Menu.h"

Menu::Menu (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramID)))
        box.addItemList (choice->choices, 1);
    else
        jassertfalse;   // a Menu needs a choice parameter

    box.setJustificationType (juce::Justification::centred);
    box.onChange = [this] { if (onChange) onChange(); };
    addAndMakeVisible (box);

    // Same style as the knob names
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (13.0f)));
    addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramID, box);
}

void Menu::resized()
{
    auto r = getLocalBounds();

    if (label.getText().isNotEmpty())
        label.setBounds (r.removeFromTop (labelHeight));

    box.setBounds (r);
}
