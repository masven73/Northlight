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
// One voice = one playing note. The Synthesiser class distributes notes across the voices.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    explicit SynthVoice (juce::AudioProcessorValueTreeState& state)
    {
        wave      = state.getRawParameterValue ("wave");
        attack    = state.getRawParameterValue ("attack");
        decay     = state.getRawParameterValue ("decay");
        sustain   = state.getRawParameterValue ("sustain");
        release   = state.getRawParameterValue ("release");
        cutoff    = state.getRawParameterValue ("cutoff");
        resonance = state.getRawParameterValue ("resonance");
    }

    void prepare (double sampleRate, int maxBlockSize)
    {
        adsr.setSampleRate (sampleRate);

        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 1 };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

        voiceBuffer.setSize (1, maxBlockSize);
    }

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<SynthSound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        frequency = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        level     = velocity;
        phase     = 0.0;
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

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        updateParameters();

        // Only allocates if the host sends a larger block than promised
        voiceBuffer.setSize (1, numSamples, false, false, true);
        auto* data = voiceBuffer.getWritePointer (0);

        const double increment = frequency / getSampleRate();

        // 1. Oscillator
        for (int i = 0; i < numSamples; ++i)
        {
            data[i] = (float) oscillatorSample (increment) * level;

            phase += increment;
            if (phase >= 1.0)
                phase -= 1.0;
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

    std::atomic<float>* wave      = nullptr;
    std::atomic<float>* attack    = nullptr;
    std::atomic<float>* decay     = nullptr;
    std::atomic<float>* sustain   = nullptr;
    std::atomic<float>* release   = nullptr;
    std::atomic<float>* cutoff    = nullptr;
    std::atomic<float>* resonance = nullptr;

    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::AudioBuffer<float> voiceBuffer;

    double frequency = 440.0;
    double phase     = 0.0;
    float  level     = 0.0f;
    int    waveform  = 1;
};
