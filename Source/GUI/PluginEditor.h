#pragma once

#include "PluginProcessor.h"
#include "GUI/DarkLookAndFeel.h"
#include "GUI/PresetBar.h"
#include "GUI/Knob.h"
#include "GUI/Menu.h"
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
    void parentHierarchyChanged() override;
    void restoreKeyboardFocus();
    void updateDimmedKnobs();
    void drawSection (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title) const;
    void drawWaveform (juce::Graphics&, juce::Rectangle<int> area, int waveform, float pulseWidth) const;

    DarkLookAndFeel lookAndFeel;   // first: must outlive all components

    NorthlightProcessor& synthProcessor;
    juce::TooltipWindow tooltipWindow { this, 600 };   // shows setTooltip() texts on hover

    PresetBar presetBar;   // in the header
    juce::Image appIcon;   // next to the title, and in the standalone window's title bar

    // Controls, panel by panel
    Menu waveMenu;
    Knob pulseWidthKnob;
    std::atomic<float>* pulseWidthParam = nullptr;
    float shownPulseWidth = -1.0f;                   // width the waveform picture was drawn with

    Menu osc2WaveMenu;
    Knob osc2PulseWidthKnob, osc2Octave, osc2Semi, osc2Detune, osc2Mix;
    std::atomic<float>* osc2PulseWidthParam = nullptr;
    float shownOsc2PulseWidth = -1.0f;

    Menu ampEnvCurveMenu;
    Knob attack, decay, sustain, release, ampVelocity;
    Menu voiceModeMenu;
    Knob glide;

    Menu filterTypeMenu, filterSlopeMenu;
    Knob cutoff, resonance, filterEnvAmount, filterKeyTrack, filterDrive, filterVelocity;
    Menu filterEnvCurveMenu;
    Knob filterAttack, filterDecay, filterSustain, filterRelease;
    Knob pitchEnvAmount, pitchEnvDecay;
    Menu lfoShapeMenu, lfoTargetMenu, lfoSyncMenu;
    Knob lfoRateKnob, lfoDepthKnob;

    Knob bendRange, vibRate;
    Knob chorusRate, chorusDepth, chorusMix;
    Menu delayModeMenu, delaySyncMenu;
    Knob delayTime, delayFeedback, delayTone, delayMix;
    Knob reverbSize, reverbDamping, reverbMix;
    Knob gain;

    Wheel pitchWheel { true }, modWheel { false };
    juce::MidiKeyboardComponent keyboard;

    const bool isStandalone;
    int focusCountdown = 0;   // timer ticks until the keyboard grabs focus (standalone only)

    juce::Rectangle<int> oscArea, osc2Area, envArea, voiceArea;
    juce::Rectangle<int> filterArea, filterEnvArea, lfoArea;
    juce::Rectangle<int> wheelsArea, pitchEnvArea, chorusArea, delayArea, reverbArea, outArea;
    juce::Rectangle<int> waveDisplay, osc2Display;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightEditor)
};
