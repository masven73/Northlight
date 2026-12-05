#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "DSP/SynthVoice.h"
#include "DSP/Effects/Chorus.h"
#include "Presets/PresetManager.h"

class NorthlightProcessor : public juce::AudioProcessor
{
public:
    NorthlightProcessor();
    ~NorthlightProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override           { return true; }
    bool producesMidi() const override          { return false; }
    bool isMidiEffect() const override          { return false; }
    // How long the effects keep sounding after the synth goes quiet (update when adding delay/reverb)
    double getTailLengthSeconds() const override { return Chorus::maxDelaySeconds; }

    // The DAW sees the factory presets as programs. (User presets come and go,
    // and hosts expect a fixed program list, so they're only in the editor's menu.)
    int getNumPrograms() override                               { return presetManager.getNumFactoryPresets(); }
    int getCurrentProgram() override                            { return juce::jmax (0, presetManager.getCurrentPresetIndex()); }
    void setCurrentProgram (int index) override                 { if (index < getNumPrograms()) presetManager.loadPreset (index); }
    const juce::String getProgramName (int index) override      { return presetManager.getPresetName (index); }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager { apvts };   // after apvts: uses it

    // Shared with the on-screen keyboard: clicked keys become MIDI notes
    juce::MidiKeyboardState keyboardState;

    // On-screen pitch/mod wheels, in MIDI units: pitch 0..16383 (centre 8192), mod 0..127.
    // processBlock turns changes into MIDI messages, so they take exactly the same path
    // as the wheels on a hardware controller.
    void setPitchWheelFromUI (int value) { pitchWheelValue = value; pitchWheelChanged = true; }
    void setModWheelFromUI (int value)   { modWheelValue = value;   modWheelChanged = true; }

    // Current wheel positions (incoming MIDI updates them too), for the editor to show
    int getPitchWheel() const noexcept { return pitchWheelValue; }
    int getModWheel() const noexcept   { return modWheelValue; }

private:
    std::atomic<int>  pitchWheelValue { 8192 }, modWheelValue { 0 };
    std::atomic<bool> pitchWheelChanged { false }, modWheelChanged { false };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    NorthlightSynthesiser synth;
    Chorus chorus;

    std::atomic<float>* gain = nullptr;
    std::atomic<float>* chorusRate = nullptr;
    std::atomic<float>* chorusDepth = nullptr;
    std::atomic<float>* chorusMix = nullptr;
    juce::SmoothedValue<float> smoothedGain;

    static constexpr int numVoices = 8;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightProcessor)
};
