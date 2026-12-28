#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// On/off switch with its name to the left, attached to an on/off parameter. Small enough for a panel's title line.
class Switch : public juce::Button
{
public:
    Switch (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name);

    static constexpr int width = 70;

    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Switch)
};
