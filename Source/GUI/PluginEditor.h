#pragma once

#include "PluginProcessor.h"
#include "GUI/DarkLookAndFeel.h"
#include "GUI/PresetBar.h"
#include "GUI/Knob.h"
#include "GUI/Wheel.h"

//==============================================================================
class NorthlightEditor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit NorthlightEditor (NorthlightProcessor&);
    ~NorthlightEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void restoreKeyboardFocus();
    void updateWaveControls();
    void drawSection (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title) const;
    void drawWaveform (juce::Graphics&, juce::Rectangle<int> area, int waveform, float pulseWidth) const;

    DarkLookAndFeel lookAndFeel;   // first: must outlive all components

    NorthlightProcessor& synthProcessor;
    juce::TooltipWindow tooltipWindow { this, 600 };   // shows setTooltip() texts on hover

    PresetBar presetBar;   // in the header

    juce::ComboBox waveBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;
    Knob pulseWidthKnob;
    std::atomic<float>* pulseWidthParam = nullptr;
    float shownPulseWidth = -1.0f;                   // width the waveform picture was drawn with

    juce::ComboBox osc2WaveBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc2WaveAttachment;
    Knob osc2PulseWidthKnob, osc2Octave, osc2Semi, osc2Detune, osc2Mix;
    std::atomic<float>* osc2PulseWidthParam = nullptr;
    float shownOsc2PulseWidth = -1.0f;

    Knob attack, decay, sustain, release, ampVelocity;
    juce::ComboBox filterTypeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterTypeAttachment;
    Knob cutoff, resonance, filterEnvAmount, filterDrive, filterVelocity;
    Knob filterAttack, filterDecay, filterSustain, filterRelease;

    juce::ComboBox lfoShapeBox, lfoTargetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfoShapeAttachment, lfoTargetAttachment;
    Knob lfoRateKnob, lfoDepthKnob;
    Knob bendRange, vibRate;
    Knob chorusRate, chorusDepth, chorusMix;

    juce::ComboBox delayModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> delayModeAttachment;
    Knob delayTime, delayFeedback, delayTone, delayMix;
    Knob reverbSize, reverbDamping, reverbMix;
    Knob gain;

    juce::ComboBox voiceModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceModeAttachment;
    Knob glide;

    Wheel pitchWheel { true }, modWheel { false };
    juce::MidiKeyboardComponent keyboard;

    const bool isStandalone;
    int focusCountdown = 0;   // timer ticks until the keyboard grabs focus (standalone only)

    juce::Rectangle<int> oscArea, osc2Area, envArea, voiceArea;
    juce::Rectangle<int> filterArea, filterEnvArea, lfoArea, wheelsArea;
    juce::Rectangle<int> chorusArea, delayArea, reverbArea, outArea;
    juce::Rectangle<int> lfoShapeLabel, lfoTargetLabel, delayModeLabel, voiceModeLabel, filterTypeLabel;
    juce::Rectangle<int> waveDisplay, osc2Display;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightEditor)
};
