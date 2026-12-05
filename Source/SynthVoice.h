#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

//==============================================================================
// A "sound" that every voice can play. Applies to all notes and MIDI channels.
struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

//==============================================================================
// Synthesiser that remembers the mod wheel position for all voices.
// JUCE only forwards controller messages to voices that are already playing,
// so a note started after the wheel moved would otherwise miss the value.
class SimpleSynthesiser : public juce::Synthesiser
{
public:
    const float& getModWheel() const noexcept { return modWheel; }

    void handleController (int midiChannel, int controllerNumber, int controllerValue) override
    {
        if (controllerNumber == 1)          // mod wheel
            modWheel = (float) controllerValue / 127.0f;
        else if (controllerNumber == 121)   // reset all controllers
            modWheel = 0.0f;

        juce::Synthesiser::handleController (midiChannel, controllerNumber, controllerValue);
    }

private:
    float modWheel = 0.0f;   // 0..1, only touched on the audio thread
};

//==============================================================================
// One voice = one playing note. The Synthesiser class distributes notes across the voices.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    SynthVoice (juce::AudioProcessorValueTreeState& state, const float& modWheelSource)
        : modWheel (modWheelSource)
    {
        wave      = state.getRawParameterValue ("wave");
        attack    = state.getRawParameterValue ("attack");
        decay     = state.getRawParameterValue ("decay");
        sustain   = state.getRawParameterValue ("sustain");
        release   = state.getRawParameterValue ("release");
        cutoff    = state.getRawParameterValue ("cutoff");
        resonance = state.getRawParameterValue ("resonance");
        bendRange = state.getRawParameterValue ("bendRange");
        vibRate   = state.getRawParameterValue ("vibRate");
    }

    void prepare (double sampleRate, int maxBlockSize)
    {
        adsr.setSampleRate (sampleRate);

        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 1 };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

        voiceBuffer.setSize (1, maxBlockSize);

        // The wheel only has 128 steps: smooth it so vibrato depth changes don't step
        vibratoDepth.reset (sampleRate, 0.05);
    }

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<SynthSound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override
    {
        noteFrequency = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        level         = velocity;
        phase         = 0.0;
        vibratoPhase  = 0.0;
        pitchWheelMoved (currentPitchWheelPosition);   // start at the wheel's current position
        vibratoDepth.setCurrentAndTargetValue (modWheel * maxVibratoSemitones);
        filter.reset();
        updateParameters();
        adsr.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            adsr.noteOff();          // let the release phase ring out
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    // MIDI pitch wheel: 0..16383, centre 8192. Stored as -1..+1, scaled by the bend range when rendering.
    void pitchWheelMoved (int newPitchWheelValue) override
    {
        pitchWheel = juce::jlimit (-1.0f, 1.0f, (float) (newPitchWheelValue - 8192) / 8191.0f);
    }

    // The mod wheel is read from SimpleSynthesiser instead (see above)
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        updateParameters();

        // Only allocates if the host sends a larger block than promised
        voiceBuffer.setSize (1, numSamples, false, false, true);
        auto* data = voiceBuffer.getWritePointer (0);

        const double sampleRate       = getSampleRate();
        const double bendSemitones    = pitchWheel * bendRange->load();
        const double vibratoIncrement = vibRate->load() / sampleRate;
        vibratoDepth.setTargetValue (modWheel * maxVibratoSemitones);

        // 1. Oscillator (pitch = note + pitch bend + vibrato, per sample)
        for (int i = 0; i < numSamples; ++i)
        {
            const double vibrato   = std::sin (juce::MathConstants<double>::twoPi * vibratoPhase) * vibratoDepth.getNextValue();
            const double increment = noteFrequency * std::exp2 ((bendSemitones + vibrato) / 12.0) / sampleRate;

            data[i] = (float) oscillatorSample (increment) * level;

            phase += increment;
            if (phase >= 1.0)
                phase -= 1.0;

            vibratoPhase += vibratoIncrement;
            if (vibratoPhase >= 1.0)
                vibratoPhase -= 1.0;
        }

        // 2. Filter
        juce::dsp::AudioBlock<float> block (voiceBuffer.getArrayOfWritePointers(), 1, (size_t) numSamples);
        filter.process (juce::dsp::ProcessContextReplacing<float> (block));

        // 3. Envelope (ADSR)
        adsr.applyEnvelopeToBuffer (voiceBuffer, 0, numSamples);

        // 4. Mix into the output buffer (all channels)
        for (int ch = 0; ch < output.getNumChannels(); ++ch)
            output.addFrom (ch, startSample, voiceBuffer, 0, 0, numSamples);

        if (! adsr.isActive())
            clearCurrentNote();      // the note has faded out, the voice is free again
    }

private:
    void updateParameters()
    {
        adsr.setParameters ({ attack->load(), decay->load(), sustain->load(), release->load() });

        const auto maxCutoff = (float) getSampleRate() * 0.45f;
        filter.setCutoffFrequency (juce::jmin (cutoff->load(), maxCutoff));
        filter.setResonance (resonance->load());

        waveform = (int) wave->load();
    }

    // PolyBLEP: smooths the jumps in saw/square so they don't sound "digital" (aliasing)
    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt;               return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return t * t + t + t + 1.0; }
        return 0.0;
    }

    double oscillatorSample (double dt) const
    {
        switch (waveform)
        {
            case 0:  // Sine
                return std::sin (juce::MathConstants<double>::twoPi * phase);

            case 1:  // Saw
                return 2.0 * phase - 1.0 - polyBlep (phase, dt);

            default: // Square
            {
                double v = phase < 0.5 ? 1.0 : -1.0;
                v += polyBlep (phase, dt);
                v -= polyBlep (std::fmod (phase + 0.5, 1.0), dt);
                return v;
            }
        }
    }

    // Vibrato depth with the mod wheel fully up: +/- half a semitone (50 cents)
    static constexpr float maxVibratoSemitones = 0.5f;

    std::atomic<float>* wave      = nullptr;
    std::atomic<float>* attack    = nullptr;
    std::atomic<float>* decay     = nullptr;
    std::atomic<float>* sustain   = nullptr;
    std::atomic<float>* release   = nullptr;
    std::atomic<float>* cutoff    = nullptr;
    std::atomic<float>* resonance = nullptr;
    std::atomic<float>* bendRange = nullptr;
    std::atomic<float>* vibRate   = nullptr;

    const float& modWheel;   // owned by SimpleSynthesiser

    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::AudioBuffer<float> voiceBuffer;
    juce::SmoothedValue<float> vibratoDepth;

    double noteFrequency = 440.0;
    double phase         = 0.0;
    double vibratoPhase  = 0.0;
    float  pitchWheel    = 0.0f;   // -1..+1
    float  level         = 0.0f;
    int    waveform      = 1;
};
