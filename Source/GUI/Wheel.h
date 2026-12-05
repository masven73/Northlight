#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Vertical wheel next to the keyboard, like on a hardware synth. Values are in MIDI units:
// the pitch wheel is 0..16383 and springs back to the centre (8192) when released;
// the mod wheel is 0..127 and stays put.
class Wheel : public juce::Slider
{
public:
    explicit Wheel (bool springsBackToCentre);

    void paint (juce::Graphics&) override;
    void stoppedDragging() override;

private:
    const bool centred;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Wheel)
};
