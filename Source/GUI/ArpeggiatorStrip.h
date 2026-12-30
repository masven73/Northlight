#pragma once

#include "GUI/Menu.h"
#include "GUI/Switch.h"

//==============================================================================
// The arpeggiator's controls in one slim row, right above the keyboard it plays from. Rate and Gate are sliders
// instead of knobs, and share the width that is left over. Rate is dimmed while Sync sets the speed.
class ArpeggiatorStrip : public juce::Component
{
public:
    explicit ArpeggiatorStrip (juce::AudioProcessorValueTreeState& state);

    static constexpr int height = 56;

    // Called regularly by the editor: follows changes from the host or a preset
    void update();

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // A horizontal slider with its value to the right; double-click resets it
    struct ValueSlider : public juce::Slider
    {
        ValueSlider (juce::AudioProcessorValueTreeState& state, const juce::String& paramID);
        juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    };

    struct Item
    {
        juce::String name;            // drawn to the left; empty for the switches, which draw their own
        juce::Component* control;
        int nameWidth, width, height;   // width 0: shares what is left over
        juce::Rectangle<int> nameArea;
    };

    Switch on, hold;
    Menu mode, range, sync;
    ValueSlider rate, gate;
    std::vector<Item> items;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpeggiatorStrip)
};
