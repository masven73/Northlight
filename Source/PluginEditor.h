#pragma once

#include "PluginProcessor.h"
#include "DarkLookAndFeel.h"

//==============================================================================
// Rotary knob + name label, attached to a parameter
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name);
    void resized() override;

private:
    juce::Slider slider;
    juce::Label  label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class SimpleSynthEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit SimpleSynthEditor (SimpleSynthProcessor&);
    ~SimpleSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawSection (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title) const;
    void drawWaveform (juce::Graphics&) const;

    DarkLookAndFeel lookAndFeel;   // first: must outlive all components

    juce::ComboBox waveBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;

    Knob attack, decay, sustain, release;
    Knob cutoff, resonance;
    Knob gain;

    juce::MidiKeyboardComponent keyboard;

    juce::Rectangle<int> oscArea, envArea, filterArea, outArea, waveDisplay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleSynthEditor)
};
