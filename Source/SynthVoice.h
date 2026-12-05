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
class NorthlightSynthesiser : public juce::Synthesiser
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
        osc2PulseWidth = state.getRawParameterValue ("osc2PulseWidth");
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
        osc2Wave   = state.getRawParameterValue ("osc2Wave");
        osc2Octave = state.getRawParameterValue ("osc2Octave");
        osc2Semi   = state.getRawParameterValue ("osc2Semi");
        osc2Detune = state.getRawParameterValue ("osc2Detune");
        osc2Mix    = state.getRawParameterValue ("osc2Mix");
        lfoShape   = state.getRawParameterValue ("lfoShape");
        lfoTarget  = state.getRawParameterValue ("lfoTarget");
        lfoRate    = state.getRawParameterValue ("lfoRate");
        lfoDepth   = state.getRawParameterValue ("lfoDepth");
    }

    void prepare (double sampleRate, int maxBlockSize)
    {
        adsr.setSampleRate (sampleRate);
        filterEnv.setSampleRate (sampleRate);
        smoothedCutoff.reset (sampleRate, 0.02);   // avoids zipper noise when the Cutoff knob is turned
        smoothedMix.reset (sampleRate, 0.02);      // same for the Osc 2 Mix knob

        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 1 };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

        voiceBuffer.setSize (1, maxBlockSize);

        // The wheel only has 128 steps: smooth it so vibrato depth changes don't step
        vibratoDepth.reset (sampleRate, 0.05);

        // ~4 ms smoothing on the LFO: takes the click out of Square/Random jumps
        lfoSmoothCoeff = 1.0 - std::exp (-1.0 / (0.004 * sampleRate));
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
        phase2        = 0.0;
        vibratoPhase  = 0.0;
        pitchWheelMoved (currentPitchWheelPosition);   // start at the wheel's current position
        vibratoDepth.setCurrentAndTargetValue (modWheel * maxVibratoSemitones);
        filter.reset();
        updateParameters();
        smoothedCutoff.setCurrentAndTargetValue (cutoff->load());   // no glide from the previous note
        smoothedMix.setCurrentAndTargetValue (osc2Mix->load());

        // The LFO restarts with every note, so each note wobbles the same way
        lfoPhase       = 0.0;
        lfoRandomValue = random.nextFloat() * 2.0f - 1.0f;
        lfoSmoothed    = lfoSample();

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

    // The mod wheel is read from NorthlightSynthesiser instead (see above)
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

        const double lfoIncrement = lfoRate->load() / sampleRate;
        const double depth        = lfoDepth->load();
        const int    target       = (int) lfoTarget->load();

        // Everything per sample, so pitch and filter sweeps are smooth
        for (int i = 0; i < numSamples; ++i)
        {
            // 0. LFO: -depth..+depth, sent to one target
            lfoSmoothed += (lfoSample() - lfoSmoothed) * lfoSmoothCoeff;
            const double lfo = lfoSmoothed * depth;

            const double lfoSemitones = target == lfoToPitch      ? lfo * maxLfoSemitones : 0.0;
            const double lfoOctaves   = target == lfoToCutoff     ? lfo * maxLfoOctaves   : 0.0;
            const double lfoWidth     = target == lfoToPulseWidth ? lfo * maxLfoWidth     : 0.0;
            const double lfoGain      = target == lfoToVolume     ? 1.0 - depth * 0.5 * (1.0 - lfoSmoothed) : 1.0;   // dips, never boosts

            const double vibrato   = std::sin (juce::MathConstants<double>::twoPi * vibratoPhase) * vibratoDepth.getNextValue();
            const double increment  = noteFrequency * std::exp2 ((bendSemitones + vibrato + lfoSemitones) / 12.0) / sampleRate;
            const double increment2 = increment * osc2Ratio;   // Osc 2: shifted by octave/semi/detune

            // 1. Oscillators (pitch = note + pitch bend + vibrato + LFO), crossfaded by Mix
            const float mix = smoothedMix.getNextValue();
            float sample = (float) oscillatorSample (waveform, phase, increment, juce::jlimit (0.05, 0.95, width + lfoWidth));

            if (mix > 0.0f)   // skip Osc 2 entirely while it's not heard
                sample += mix * ((float) oscillatorSample (waveform2, phase2, increment2, juce::jlimit (0.05, 0.95, width2 + lfoWidth)) - sample);

            sample *= level;

            // 2. Filter: cutoff = knob value, moved up/down by the filter envelope and LFO (in octaves)
            const float cutoffHz = smoothedCutoff.getNextValue() * std::exp2 (filterEnv.getNextSample() * envOctaves + (float) lfoOctaves);
            filter.setCutoffFrequency (juce::jlimit (20.0f, maxCutoff, cutoffHz));
            sample = filter.processSample (0, sample);

            // 3. Amp envelope (and LFO tremolo)
            data[i] = sample * adsr.getNextSample() * (float) lfoGain;

            lfoPhase += lfoIncrement;
            if (lfoPhase >= 1.0)
            {
                lfoPhase -= 1.0;
                lfoRandomValue = random.nextFloat() * 2.0f - 1.0f;   // Random: new value each cycle
            }

            phase += increment;
            if (phase >= 1.0)
                phase -= 1.0;

            // Keeps running even when Mix is 0, so turning Mix up mid-note doesn't click
            phase2 += increment2;
            phase2 -= std::floor (phase2);   // can step more than one cycle at very high pitches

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
        width2   = osc2PulseWidth->load();

        waveform2 = (int) osc2Wave->load();
        osc2Ratio = std::exp2 ((osc2Octave->load() * 12.0 + osc2Semi->load() + osc2Detune->load() / 100.0) / 12.0);
        smoothedMix.setTargetValue (osc2Mix->load());

        lfoShapeIndex = (int) lfoShape->load();
    }

    // LFO shapes and targets, in the same order as the "lfoShape" / "lfoTarget" parameter choices
    enum LfoShape  { lfoSine, lfoTriangle, lfoSaw, lfoSquare, lfoRandom };
    enum LfoTarget { lfoToCutoff, lfoToPitch, lfoToVolume, lfoToPulseWidth };

    // How far each target moves with Depth at 100 %
    static constexpr double maxLfoOctaves   = 4.0;    // cutoff
    static constexpr double maxLfoSemitones = 12.0;   // pitch
    static constexpr double maxLfoWidth     = 0.45;   // pulse width (0..1 of a cycle)

    // Raw LFO value, -1..+1. Sine and triangle start at 0 going up.
    double lfoSample() const
    {
        switch (lfoShapeIndex)
        {
            case lfoSine:     return std::sin (juce::MathConstants<double>::twoPi * lfoPhase);
            case lfoTriangle: return 4.0 * std::abs (std::fmod (lfoPhase + 0.75, 1.0) - 0.5) - 1.0;
            case lfoSaw:      return 2.0 * lfoPhase - 1.0;
            case lfoSquare:   return lfoPhase < 0.5 ? 1.0 : -1.0;
            default:          return lfoRandomValue;
        }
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

    double oscillatorSample (int shape, double p, double dt, double pw)
    {
        switch (shape)
        {
            case sine:
                return std::sin (juce::MathConstants<double>::twoPi * p);

            case saw:
                return 2.0 * p - 1.0 - polyBlep (p, dt);

            case square:
            {
                double v = p < 0.5 ? 1.0 : -1.0;
                v += polyBlep (p, dt);
                v -= polyBlep (std::fmod (p + 0.5, 1.0), dt);
                return v;
            }

            case triangle:
            {
                // Shifted by 3/4 cycle so it starts at 0 going up, like the sine.
                // Peak at q = 0, valley at q = 0.5; the slope changes by 8 per cycle at each corner.
                const double q = std::fmod (p + 0.75, 1.0);
                double v = 4.0 * std::abs (q - 0.5) - 1.0;
                v += 8.0 * dt * (polyBlamp (std::fmod (q + 0.5, 1.0), dt) - polyBlamp (q, dt));
                return v;
            }

            case pulse:
            {
                // High for the first 'pw' (pulse width) of each cycle. Subtracting the average
                // keeps narrow pulses centred around 0 (no DC offset).
                double v = p < pw ? 1.0 : -1.0;
                v += polyBlep (p, dt);
                v -= polyBlep (std::fmod (p + 1.0 - pw, 1.0), dt);
                return v - (2.0 * pw - 1.0);
            }

            default: // noise: no pitch, the filter and envelopes shape it
                return random.nextFloat() * 2.0f - 1.0f;
        }
    }

    // Vibrato depth with the mod wheel fully up: +/- half a semitone (50 cents)
    static constexpr float maxVibratoSemitones = 0.5f;

    std::atomic<float>* wave      = nullptr;
    std::atomic<float>* pulseWidth = nullptr;
    std::atomic<float>* osc2PulseWidth = nullptr;
    std::atomic<float>* osc2Wave   = nullptr;
    std::atomic<float>* osc2Octave = nullptr;
    std::atomic<float>* osc2Semi   = nullptr;
    std::atomic<float>* osc2Detune = nullptr;
    std::atomic<float>* osc2Mix    = nullptr;
    std::atomic<float>* lfoShape   = nullptr;
    std::atomic<float>* lfoTarget  = nullptr;
    std::atomic<float>* lfoRate    = nullptr;
    std::atomic<float>* lfoDepth   = nullptr;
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

    const float& modWheel;   // owned by NorthlightSynthesiser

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
    double width         = 0.5;   // Osc 1 pulse width, 0..1 of a cycle
    double width2        = 0.5;   // Osc 2 pulse width

    // Osc 2
    int    waveform2     = saw;
    double phase2        = 0.0;
    double osc2Ratio     = 1.0;   // frequency relative to Osc 1
    juce::SmoothedValue<float> smoothedMix;

    // LFO
    int    lfoShapeIndex  = lfoSine;
    double lfoPhase       = 0.0;
    double lfoRandomValue = 0.0;   // current step of the Random shape
    double lfoSmoothed    = 0.0;
    double lfoSmoothCoeff = 1.0;
    juce::Random random;          // for the noise waveform
};
