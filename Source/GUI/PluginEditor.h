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
    // Everything is laid out at the design size (designWidth x designHeight) on this canvas, which is then
    // scaled to the window: dragging the window's corner makes everything bigger or smaller together.
    struct Canvas : public juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };

    void timerCallback() override;
    void layOutCanvas();
    void paintCanvas (juce::Graphics&);
    void parentHierarchyChanged() override;
    void restoreKeyboardFocus();
    void updateDimmedKnobs();
    void drawSection (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title) const;
    void drawWaveform (juce::Graphics&, juce::Rectangle<int> area, int waveform, float pulseWidth) const;

    DarkLookAndFeel lookAndFeel;   // first: must outlive all components

    NorthlightProcessor& synthProcessor;
    Canvas canvas;
    juce::TooltipWindow tooltipWindow { this, 600 };   // shows setTooltip() texts on hover

    PresetBar presetBar;   // in the header
    juce::Image appIcon;   // next to the title, and in the standalone window's title bar

    // Controls, panel by panel
    Menu waveMenu;
    Knob pulseWidthKnob;
    Menu subWaveMenu, subOctaveMenu;
    Knob subMix;
    std::atomic<float>* pulseWidthParam = nullptr;
    float shownPulseWidth = -1.0f;                   // width the waveform picture was drawn with

    Menu osc2WaveMenu;
    Knob osc2PulseWidthKnob, osc2Octave, osc2Semi, osc2Detune, osc2Mix;
    std::atomic<float>* osc2PulseWidthParam = nullptr;
    float shownOsc2PulseWidth = -1.0f;

    Menu ampEnvCurveMenu;
    Knob attack, decay, sustain, release, ampVelocity;
    Menu voiceModeMenu, unisonPhaseMenu;
    Knob glide, unisonVoices, unisonDetune, unisonWidth, voiceSpread;

    Menu filterTypeMenu, filterSlopeMenu;
    Knob cutoff, resonance, filterEnvAmount, filterKeyTrack, filterDrive, filterVelocity;
    Menu filterEnvCurveMenu;
    Knob filterAttack, filterDecay, filterSustain, filterRelease;
    Knob pitchEnvAmount, pitchEnvDecay;
    Menu lfoShapeMenu, lfoTargetMenu, lfoSyncMenu;
    Knob lfoRateKnob, lfoDepthKnob;

    Knob bendRange, vibRate;
    Menu chorusModeMenu;
    Knob chorusRate, chorusDepth, chorusMix;
    Menu delayModeMenu, delaySyncMenu;
    Knob delayTime, delayFeedback, delayTone, delayMix;
    Knob reverbSize, reverbDamping, reverbMix;
    Knob gain;

    Wheel pitchWheel { true }, modWheel { false };
    juce::MidiKeyboardComponent keyboard;

    const bool isStandalone;
    bool sizeRestored = false;   // the window has its saved size: from now on, resizing saves the scale
    int focusCountdown = 0;   // timer ticks until the keyboard grabs focus (standalone only)

    juce::Rectangle<int> oscArea, osc2Area, envArea, voiceArea;
    juce::Rectangle<int> filterArea, filterEnvArea, lfoArea;
    juce::Rectangle<int> wheelsArea, pitchEnvArea, chorusArea, delayArea, reverbArea, outArea;
    juce::Rectangle<int> waveDisplay, osc2Display;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightEditor)
};
