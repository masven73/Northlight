#include "DSP/SynthVoice.h"
#include "Parameters.h"

SynthVoice::SynthVoice (juce::AudioProcessorValueTreeState& state, const float& modWheelSource, const double& tempoSource)
    : modWheel (modWheelSource), tempo (tempoSource)
{
    wave            = getRawParameter (state, ParamID::wave);
    pulseWidth      = getRawParameter (state, ParamID::pulseWidth);
    osc2Wave        = getRawParameter (state, ParamID::osc2Wave);
    osc2PulseWidth  = getRawParameter (state, ParamID::osc2PulseWidth);
    osc2Octave      = getRawParameter (state, ParamID::osc2Octave);
    osc2Semi        = getRawParameter (state, ParamID::osc2Semi);
    osc2Detune      = getRawParameter (state, ParamID::osc2Detune);
    osc2Mix         = getRawParameter (state, ParamID::osc2Mix);
    attack          = getRawParameter (state, ParamID::attack);
    decay           = getRawParameter (state, ParamID::decay);
    sustain         = getRawParameter (state, ParamID::sustain);
    release         = getRawParameter (state, ParamID::release);
    cutoff          = getRawParameter (state, ParamID::cutoff);
    resonance       = getRawParameter (state, ParamID::resonance);
    filterEnvAmount = getRawParameter (state, ParamID::filterEnvAmount);
    filterType      = getRawParameter (state, ParamID::filterType);
    filterSlope     = getRawParameter (state, ParamID::filterSlope);
    filterDrive     = getRawParameter (state, ParamID::filterDrive);
    filterVelocity  = getRawParameter (state, ParamID::filterVelocity);
    ampVelocity     = getRawParameter (state, ParamID::ampVelocity);
    filterAttack    = getRawParameter (state, ParamID::filterAttack);
    filterDecay     = getRawParameter (state, ParamID::filterDecay);
    filterSustain   = getRawParameter (state, ParamID::filterSustain);
    filterRelease   = getRawParameter (state, ParamID::filterRelease);
    lfoShape        = getRawParameter (state, ParamID::lfoShape);
    lfoTarget       = getRawParameter (state, ParamID::lfoTarget);
    lfoRate         = getRawParameter (state, ParamID::lfoRate);
    lfoDepth        = getRawParameter (state, ParamID::lfoDepth);
    lfoSync         = getRawParameter (state, ParamID::lfoSync);
    bendRange       = getRawParameter (state, ParamID::bendRange);
    vibRate         = getRawParameter (state, ParamID::vibRate);
    glideTime       = getRawParameter (state, ParamID::glide);
    pitchEnvAmount  = getRawParameter (state, ParamID::pitchEnvAmount);
    pitchEnvDecay   = getRawParameter (state, ParamID::pitchEnvDecay);
}

void SynthVoice::prepare (double sampleRate, int maxBlockSize)
{
    adsr.setSampleRate (sampleRate);
    filterEnv.setSampleRate (sampleRate);
    smoothedCutoff.reset (sampleRate, 0.02);   // avoids zipper noise when the Cutoff knob is turned
    smoothedMix.reset (sampleRate, 0.02);      // same for the Osc 2 Mix knob
    smoothedLevel.reset (sampleRate, 0.005);   // a Mono note with a new velocity changes level without a click
    smoothedDrive.reset (sampleRate, 0.02);
    smoothedSlope.reset (sampleRate, 0.02);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 1 };
    filter.prepare (spec);
    filter2.prepare (spec);
    filter2.setResonance (secondStageQ);
    activeFilterType = -1;   // updateParameters() sets the type

    voiceBuffer.setSize (1, maxBlockSize);

    declickCoeff  = (float) std::exp (-1.0 / (0.003 * sampleRate));   // fades to about 1 % in 15 ms
    declickOffset = 0.0f;
    lastOutput    = 0.0f;

    // The wheel only has 128 steps: smooth it so vibrato depth changes don't step
    vibratoDepth.reset (sampleRate, 0.05);

    lfo.prepare (sampleRate);
}

void SynthVoice::startNote (int midiNote, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    const auto start      = std::exchange (nextStart, NoteStart {});   // used once, then back to a fresh note
    const bool continuing = start.continueSound;
    const bool retrigger  = start.retrigger || ! continuing || noteReleased;   // a released sound always restarts

    noteReleased = false;
    startGlide (midiNote, start.glide);
    pitchWheelMoved (currentPitchWheelPosition);   // start at the wheel's current position

    if (retrigger)
        noteVelocity = velocity;   // before updateParameters(): the cutoff depends on it

    if (! continuing)
    {
        smoothedLevel.setCurrentAndTargetValue (getLevel (velocity));
        osc1.reset();
        osc2.reset();
        vibratoPhase = 0.0;
        vibratoDepth.setCurrentAndTargetValue (modWheel * maxVibratoSemitones);
        filter.reset();
        filter2.reset();
        updateParameters();
        smoothedCutoff.setCurrentAndTargetValue (getCutoffTarget());   // no slide from the previous note's cutoff
        smoothedMix.setCurrentAndTargetValue (osc2Mix->load());
        smoothedDrive.setCurrentAndTargetValue (filterDrive->load());
        smoothedSlope.setCurrentAndTargetValue (smoothedSlope.getTargetValue());
    }
    else if (retrigger)
    {
        smoothedLevel.setTargetValue (getLevel (velocity));   // a legato note keeps the level its phrase started with
    }

    if (retrigger)
    {
        // The LFO restarts with every note, so each note wobbles the same way
        // (after updateParameters, so it starts with the current shape)
        lfo.reset();
        pitchEnvLevel = 1.0;   // the pitch envelope too (a legato note keeps sliding where it is)

        // When continuing, juce::ADSR attacks from the level it's at, so there's no click
        adsr.noteOn();
        filterEnv.noteOn();
    }
}

// Glide: a straight line in semitones from this voice's previous pitch, taking the Glide time
// whatever the interval. Off (or nothing to glide from): the pitch jumps.
void SynthVoice::startGlide (int midiNote, bool allowGlide)
{
    targetNote = midiNote;
    const double seconds = glideTime->load();

    if (allowGlide && currentNote >= 0.0 && seconds > 0.0 && ! juce::exactlyEqual (currentNote, targetNote))
    {
        glideSamplesLeft = juce::jmax (1, juce::roundToInt (seconds * getSampleRate()));
        glideStep        = (targetNote - currentNote) / glideSamplesLeft;
    }
    else
    {
        currentNote      = targetNote;
        glideSamplesLeft = 0;
    }
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        noteReleased = true;
        adsr.noteOff();
        filterEnv.noteOff();          // let the release phase ring out
    }
    else if (nextStart.continueSound)
    {
        // Mono/Legato moving this sounding voice to a new note: Synthesiser::startVoice() stops the
        // voice first, but the sound carries straight on into the next note
        clearCurrentNote();
    }
    else
    {
        declickOffset = lastOutput;   // cut off mid-sound: fade out from where it was (see renderNextBlock)
        adsr.reset();
        filterEnv.reset();
        clearCurrentNote();
    }
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    if (! isVoiceActive())
    {
        renderDeclickOnly (output, startSample, numSamples);
        return;
    }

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

    // LFO speed: the Rate knob, or synced to a note length at the host's tempo
    const int    lfoDivision  = (int) lfoSync->load();
    const double lfoHz        = lfoDivision != SyncDivision::off ? SyncDivision::getHz (lfoDivision, tempo) : (double) lfoRate->load();
    const double lfoIncrement = lfoHz / sampleRate;
    const double depth        = lfoDepth->load();
    const int    target       = (int) lfoTarget->load();

    // Pitch envelope: exponential, down to 1 % of Amount after the Decay time (an analog kick drum's quick drop)
    const double pitchEnvSemitones = pitchEnvAmount->load();
    const double pitchEnvCoeff     = std::exp (std::log (0.01) / (juce::jmax (0.001, (double) pitchEnvDecay->load()) * sampleRate));

    // Everything per sample, so pitch and filter sweeps are smooth
    for (int i = 0; i < numSamples; ++i)
    {
        // 0. LFO: -depth..+depth, sent to one target
        const double lfoValue  = lfo.getNextSample (lfoIncrement);
        const double lfoAmount = lfoValue * depth;

        const double lfoSemitones = target == LfoTarget::pitch      ? lfoAmount * maxLfoSemitones : 0.0;
        const double lfoOctaves   = target == LfoTarget::cutoff     ? lfoAmount * maxLfoOctaves   : 0.0;
        const double lfoWidth     = target == LfoTarget::pulseWidth ? lfoAmount * maxLfoWidth     : 0.0;
        const double lfoGain      = target == LfoTarget::volume     ? 1.0 - depth * 0.5 * (1.0 - lfoValue) : 1.0;   // dips, never boosts

        if (glideSamplesLeft > 0)
        {
            currentNote += glideStep;
            if (--glideSamplesLeft == 0)
                currentNote = targetNote;   // exactly on pitch, no rounding drift
        }

        const double vibrato    = std::sin (juce::MathConstants<double>::twoPi * vibratoPhase) * vibratoDepth.getNextValue();
        const double pitchEnv   = pitchEnvSemitones * pitchEnvLevel;
        pitchEnvLevel = pitchEnvLevel > 1.0e-6 ? pitchEnvLevel * pitchEnvCoeff : 0.0;   // 0 once done (no denormals)

        const double semitones  = currentNote - 69.0 + bendSemitones + vibrato + lfoSemitones + pitchEnv;   // from A4
        const double increment  = 440.0 * std::exp2 (semitones / 12.0) / sampleRate;
        const double increment2 = increment * osc2Ratio;   // Osc 2: shifted by octave/semi/detune

        // 1. Oscillators (pitch = note or glide + pitch bend + vibrato + LFO + pitch envelope), crossfaded by Mix
        const float mix = smoothedMix.getNextValue();
        float sample = (float) osc1.getSample (waveform1, increment, clampWidth (width1 + lfoWidth));

        if (mix > 0.0f)   // skip Osc 2 entirely while it's not heard
            sample += mix * ((float) osc2.getSample (waveform2, increment2, clampWidth (width2 + lfoWidth)) - sample);

        sample *= smoothedLevel.getNextValue();

        // 2. Drive, after velocity: harder notes drive harder
        const float drive = smoothedDrive.getNextValue();
        if (drive > 0.0f)
            sample = saturate (sample, drive);

        // 3. Filter: cutoff = knob value (lowered for softer notes by Velocity), moved by the filter envelope and LFO (in octaves)
        const float cutoffHz = smoothedCutoff.getNextValue() * std::exp2 (filterEnv.getNextSample() * envOctaves + (float) lfoOctaves);
        const float clampedCutoff = juce::jlimit (20.0f, maxCutoff, cutoffHz);
        filter.setCutoffFrequency (clampedCutoff);
        filter2.setCutoffFrequency (clampedCutoff);
        const float stage1 = filter.processSample (0, sample);

        // 24 dB: a second stage after the first. It always runs, so switching Slope crossfades without a click.
        float stage2 = filter2.processSample (0, stage1);
        if (activeFilterType == FilterType::bandPass)
            stage2 *= secondStageBandGain;

        sample = stage1 + smoothedSlope.getNextValue() * (stage2 - stage1);

        // 4. Amp envelope (and LFO tremolo)
        data[i] = sample * adsr.getNextSample() * (float) lfoGain + declickOffset;
        declickOffset *= declickCoeff;

        osc1.advance (increment);
        osc2.advance (increment2);   // keeps running even when Mix is 0, so turning Mix up mid-note doesn't click

        vibratoPhase += vibratoIncrement;
        if (vibratoPhase >= 1.0)
            vibratoPhase -= 1.0;
    }

    lastOutput = numSamples > 0 ? data[numSamples - 1] : lastOutput;

    // 5. Mix into the output buffer (all channels)
    for (int ch = 0; ch < output.getNumChannels(); ++ch)
        output.addFrom (ch, startSample, voiceBuffer, 0, 0, numSamples);

    if (! adsr.isActive())
        clearCurrentNote();      // the note has faded out, the voice is free again
}

// A free voice whose note was cut off: only the fade-out of its last level (if any is left)
void SynthVoice::renderDeclickOnly (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    if (std::abs (declickOffset) < 1.0e-6f)
    {
        declickOffset = lastOutput = 0.0f;
        return;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        for (int ch = 0; ch < output.getNumChannels(); ++ch)
            output.getWritePointer (ch)[startSample + i] += declickOffset;

        declickOffset *= declickCoeff;
    }

    lastOutput = declickOffset;
}

void SynthVoice::updateParameters()
{
    updateEnvelope (adsr,      { attack->load(),       decay->load(),       sustain->load(),       release->load() });
    updateEnvelope (filterEnv, { filterAttack->load(), filterDecay->load(), filterSustain->load(), filterRelease->load() });

    smoothedCutoff.setTargetValue (getCutoffTarget());
    filter.setResonance (resonance->load());
    smoothedDrive.setTargetValue (filterDrive->load());
    smoothedSlope.setTargetValue ((int) filterSlope->load() == FilterSlope::db24 ? 1.0f : 0.0f);

    // Switching type keeps the filter's state: the output just comes from a different tap
    const int type = (int) filterType->load();
    if (type != activeFilterType)
    {
        using T = juce::dsp::StateVariableTPTFilterType;
        const auto svfType = type == FilterType::highPass ? T::highpass : type == FilterType::bandPass ? T::bandpass : T::lowpass;
        filter.setType (svfType);
        filter2.setType (svfType);
        activeFilterType = type;
    }

    waveform1 = (int) wave->load();
    width1    = pulseWidth->load();

    waveform2 = (int) osc2Wave->load();
    width2    = osc2PulseWidth->load();
    osc2Ratio = std::exp2 ((osc2Octave->load() * 12.0 + osc2Semi->load() + osc2Detune->load() / 100.0) / 12.0);
    smoothedMix.setTargetValue (osc2Mix->load());

    lfo.setShape ((int) lfoShape->load());
}

// Cutoff knob, lowered for softer notes: at Velocity 100 % the hardest note plays at the knob's value
// and the softest 4 octaves below it. At Velocity 0 every note plays at the knob's value.
float SynthVoice::getCutoffTarget() const
{
    return cutoff->load() * std::exp2 (filterVelocity->load() * maxVelocityOctaves * (noteVelocity - 1.0f));
}

// Note level from velocity, set when the note starts. Amp Velocity 100 %: the level is the velocity
// (as in 1.0.0); 0 %: every note plays at full level; in between, soft notes are less quiet.
float SynthVoice::getLevel (float velocity) const
{
    const float sensitivity = ampVelocity->load();
    return sensitivity >= 1.0f ? velocity   // exactly the 1.0.0 level, no rounding difference
                               : 1.0f - sensitivity * (1.0f - velocity);
}

// juce::ADSR::setParameters recalculates the release speed from the sustain level, replacing
// the one noteOff() worked out from the level the key was released at. Calling it every block
// made releases too slow after a note let go during attack/decay, and with Sustain at 0 they
// never ended. So: only apply changed settings, and restart a running release from the current level.
void SynthVoice::updateEnvelope (juce::ADSR& envelope, const juce::ADSR::Parameters& p)
{
    const auto& current = envelope.getParameters();
    if (juce::exactlyEqual (p.attack, current.attack) && juce::exactlyEqual (p.decay, current.decay)
        && juce::exactlyEqual (p.sustain, current.sustain) && juce::exactlyEqual (p.release, current.release))
        return;

    envelope.setParameters (p);

    if (noteReleased)
        envelope.noteOff();
}
