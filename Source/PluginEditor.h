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
// Vertical wheel next to the keyboard, like on a hardware synth.
// The pitch wheel springs back to the centre when released; the mod wheel stays put.
class Wheel : public juce::Slider
{
public:
    explicit Wheel (bool springsBackToCentre);
    void paint (juce::Graphics&) override;
    void stoppedDragging() override;

private:
    const bool centred;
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
    void refreshPresetBox();
    void savePresetClicked();
    void deletePresetClicked();
    void savePreset (const juce::String& name);
    void restoreKeyboardFocus();
    void updateWaveControls();
    void drawSection (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title) const;
    void drawWaveform (juce::Graphics&, juce::Rectangle<int> area, int waveform, float pulseWidth) const;

    DarkLookAndFeel lookAndFeel;   // first: must outlive all components

    SimpleSynthProcessor& synthProcessor;
    juce::TooltipWindow tooltipWindow { this, 600 };   // shows setTooltip() texts on hover

    // Preset bar in the header
    juce::ComboBox presetBox;
    juce::TextButton prevPresetButton { "<" }, nextPresetButton { ">" };
    juce::TextButton savePresetButton { "Save" }, deletePresetButton { "Delete" };
    juce::String shownPresetName;                    // to notice preset changes from the host
    std::unique_ptr<juce::AlertWindow> nameDialog;   // "Save preset" name prompt
    juce::ScopedMessageBox messageBox;               // confirm/info boxes, closed with the editor

    juce::ComboBox waveBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;
    Knob pulseWidthKnob;
    std::atomic<float>* pulseWidthParam = nullptr;
    float shownPulseWidth = -1.0f;                   // width the waveform picture was drawn with
    static constexpr int pulseWaveIndex = 4;         // "Pulse" in the wave parameter's choices

    juce::ComboBox osc2WaveBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc2WaveAttachment;
    Knob osc2PulseWidthKnob, osc2Octave, osc2Semi, osc2Detune, osc2Mix;
    std::atomic<float>* osc2PulseWidthParam = nullptr;
    float shownOsc2PulseWidth = -1.0f;

    Knob attack, decay, sustain, release;
    Knob cutoff, resonance, filterEnvAmount;
    Knob filterAttack, filterDecay, filterSustain, filterRelease;

    juce::ComboBox lfoShapeBox, lfoTargetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfoShapeAttachment, lfoTargetAttachment;
    Knob lfoRateKnob, lfoDepthKnob;
    Knob bendRange, vibRate;
    Knob gain;

    Wheel pitchWheel { true }, modWheel { false };
    juce::MidiKeyboardComponent keyboard;

    const bool isStandalone;
    int focusCountdown = 0;   // timer ticks until the keyboard grabs focus (standalone only)

    juce::Rectangle<int> oscArea, osc2Area, envArea, filterArea, filterEnvArea, lfoArea, wheelsArea, outArea;
    juce::Rectangle<int> lfoShapeLabel, lfoTargetLabel;
    juce::Rectangle<int> waveDisplay, osc2Display;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleSynthEditor)
};
