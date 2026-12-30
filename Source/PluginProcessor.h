#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "DSP/Arpeggiator.h"
#include "DSP/NorthlightSynthesiser.h"
#include "DSP/Effects/EffectChain.h"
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
    // How long the effects keep sounding after the synth goes quiet, with the current settings
    double getTailLengthSeconds() const override { return effects.getTailLengthSeconds(); }

    // The DAW sees the factory presets as programs. (User presets come and go,
    // and hosts expect a fixed program list, so they're only in the editor's menu.)
    int getNumPrograms() override                               { return presetManager.getNumFactoryPresets(); }
    int getCurrentProgram() override                            { return juce::jmax (0, presetManager.getCurrentPresetIndex()); }
    void setCurrentProgram (int index) override                 { if (index < getNumPrograms()) presetManager.loadPreset (index); }
    const juce::String getProgramName (int index) override      { return presetManager.getPresetName (index); }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Voices for Poly mode. Pads with long releases need many: when all are busy, a sounding note gives up its voice.
    static constexpr int numVoices = 16;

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

    Arpeggiator arpeggiator { apvts };           // turns the incoming notes into the synth's
    VoiceParameters voiceParameters { apvts };   // shared by all voices
    NorthlightSynthesiser synth;
    EffectChain effects { apvts };   // chorus, delay, reverb

    std::atomic<float>* gain = nullptr;
    double tempo = SyncDivision::defaultTempo;   // BPM
    juce::SmoothedValue<float> smoothedGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightProcessor)
};
