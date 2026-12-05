#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// Rotary knob with its name above and value below, attached to a parameter.
// Double-click resets it to the parameter's default.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name);

    static constexpr int width = 84;   // the editor lays out its panels in multiples of this

    void resized() override;

    // Shown when hovering over the knob
    void setTooltip (const juce::String& text) { slider.setTooltip (text); }

private:
    juce::Slider slider;
    juce::Label  label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};
