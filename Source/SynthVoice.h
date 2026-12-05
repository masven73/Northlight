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
        pulseWidth = state.getRawParameterValue ("pulseWidth");
        attack    = state.getRawParameterValue ("attack");
        decay     = state.getRawParameterValue ("decay");
        sustain   = state.getRawParameterValue ("sustain");
        release   = state.getRawParameterValue ("release");
        cutoff    = state.getRawParameterValue ("cutoff");
        resonance = state.getRawParameterValue ("resonance");
        filterEnvAmount = state.getRawParameterValue ("filterEnvAmount");
        filterAttack    = state.getRawParameterValue ("filterAttack");
        filterDecay     = state.getRawParameterValue ("filterDecay");
        filterSustain   = state.getRawParameterValue ("filterSustain");
        filterRelease   = state.getRawParameterValue ("filterRelease");
        bendRange = state.getRawParameterValue ("bendRange");
        vibRate   = state.getRawParameterValue ("vibRate");
    }

    void prepare (double sampleRate, int maxBlockSize)
    {
        adsr.setSampleRate (sampleRate);
        filterEnv.setSampleRate (sampleRate);
        smoothedCutoff.reset (sampleRate, 0.02);   // avoids zipper noise when the Cutoff knob is turned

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
        smoothedCutoff.setCurrentAndTargetValue (cutoff->load());   // no glide from the previous note
        adsr.noteOn();
        filterEnv.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            adsr.noteOff();
            filterEnv.noteOff();          // let the release phase ring out
        }
        else
        {
            adsr.reset();
            filterEnv.reset();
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

        const float maxCutoff  = (float) sampleRate * 0.45f;
        const float envOctaves = filterEnvAmount->load();

        // Everything per sample, so pitch and filter sweeps are smooth
        for (int i = 0; i < numSamples; ++i)
        {
            const double vibrato   = std::sin (juce::MathConstants<double>::twoPi * vibratoPhase) * vibratoDepth.getNextValue();
            const double increment = noteFrequency * std::exp2 ((bendSemitones + vibrato) / 12.0) / sampleRate;

            // 1. Oscillator (pitch = note + pitch bend + vibrato)
            float sample = (float) oscillatorSample (increment) * level;

            // 2. Filter: cutoff = knob value, moved up/down by the filter envelope (in octaves)
            const float cutoffHz = smoothedCutoff.getNextValue() * std::exp2 (filterEnv.getNextSample() * envOctaves);
            filter.setCutoffFrequency (juce::jlimit (20.0f, maxCutoff, cutoffHz));
            sample = filter.processSample (0, sample);

            // 3. Amp envelope
            data[i] = sample * adsr.getNextSample();

            phase += increment;
            if (phase >= 1.0)
                phase -= 1.0;

            vibratoPhase += vibratoIncrement;
            if (vibratoPhase >= 1.0)
                vibratoPhase -= 1.0;
        }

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
        filterEnv.setParameters ({ filterAttack->load(), filterDecay->load(), filterSustain->load(), filterRelease->load() });

        smoothedCutoff.setTargetValue (cutoff->load());
        filter.setResonance (resonance->load());

        waveform = (int) wave->load();
        width    = pulseWidth->load();
    }

    // PolyBLEP: smooths the jumps in saw/square/pulse so they don't sound "digital" (aliasing)
    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt;               return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return t * t + t + t + 1.0; }
        return 0.0;
    }

    // PolyBLAMP: the same idea for corners (triangle). Integral of the polyBLEP correction.
    static double polyBlamp (double t, double dt)
    {
        if (t < dt)       { const double v = 1.0 - t / dt;           return v * v * v / 6.0; }
        if (t > 1.0 - dt) { const double v = 1.0 - (1.0 - t) / dt;   return v * v * v / 6.0; }
        return 0.0;
    }

    // Waveform order must match the "wave" parameter's choices
    enum Waveform { sine, saw, square, triangle, pulse, noise };

    double oscillatorSample (double dt)
    {
        switch (waveform)
        {
            case sine:
                return std::sin (juce::MathConstants<double>::twoPi * phase);

            case saw:
                return 2.0 * phase - 1.0 - polyBlep (phase, dt);

            case square:
            {
                double v = phase < 0.5 ? 1.0 : -1.0;
                v += polyBlep (phase, dt);
                v -= polyBlep (std::fmod (phase + 0.5, 1.0), dt);
                return v;
            }

            case triangle:
            {
                // Shifted by 3/4 cycle so it starts at 0 going up, like the sine.
                // Peak at q = 0, valley at q = 0.5; the slope changes by 8 per cycle at each corner.
                const double q = std::fmod (phase + 0.75, 1.0);
                double v = 4.0 * std::abs (q - 0.5) - 1.0;
                v += 8.0 * dt * (polyBlamp (std::fmod (q + 0.5, 1.0), dt) - polyBlamp (q, dt));
                return v;
            }

            case pulse:
            {
                // High for the first 'width' of each cycle. Subtracting the average
                // keeps narrow pulses centred around 0 (no DC offset).
                double v = phase < width ? 1.0 : -1.0;
                v += polyBlep (phase, dt);
                v -= polyBlep (std::fmod (phase + 1.0 - width, 1.0), dt);
                return v - (2.0 * width - 1.0);
            }

            default: // noise: no pitch, the filter and envelopes shape it
                return random.nextFloat() * 2.0f - 1.0f;
        }
    }

    // Vibrato depth with the mod wheel fully up: +/- half a semitone (50 cents)
    static constexpr float maxVibratoSemitones = 0.5f;

    std::atomic<float>* wave      = nullptr;
    std::atomic<float>* pulseWidth = nullptr;
    std::atomic<float>* attack    = nullptr;
    std::atomic<float>* decay     = nullptr;
    std::atomic<float>* sustain   = nullptr;
    std::atomic<float>* release   = nullptr;
    std::atomic<float>* cutoff    = nullptr;
    std::atomic<float>* resonance = nullptr;
    std::atomic<float>* filterEnvAmount = nullptr;
    std::atomic<float>* filterAttack    = nullptr;
    std::atomic<float>* filterDecay     = nullptr;
    std::atomic<float>* filterSustain   = nullptr;
    std::atomic<float>* filterRelease   = nullptr;
    std::atomic<float>* bendRange = nullptr;
    std::atomic<float>* vibRate   = nullptr;

    const float& modWheel;   // owned by SimpleSynthesiser

    juce::ADSR adsr;          // amplitude
    juce::ADSR filterEnv;     // filter cutoff
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedCutoff { 5000.0f };
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::AudioBuffer<float> voiceBuffer;
    juce::SmoothedValue<float> vibratoDepth;

    double noteFrequency = 440.0;
    double phase         = 0.0;
    double vibratoPhase  = 0.0;
    float  pitchWheel    = 0.0f;   // -1..+1
    float  level         = 0.0f;
    int    waveform      = saw;
    double width         = 0.5;   // pulse width, 0..1 of a cycle
    juce::Random random;          // for the noise waveform
};
