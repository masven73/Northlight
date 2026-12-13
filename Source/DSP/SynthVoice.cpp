#include "DSP/SynthVoice.h"
#include "Parameters.h"

SynthVoice::SynthVoice (juce::AudioProcessorValueTreeState& state, const float& modWheelSource, const double& tempoSource,
                        int voiceIndex)
    : modWheel (modWheelSource), tempo (tempoSource), random ((voiceIndex + 1) * 7919)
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
    ampEnvCurve     = getRawParameter (state, ParamID::ampEnvCurve);
    filterEnvCurve  = getRawParameter (state, ParamID::filterEnvCurve);
    filterKeyTrack  = getRawParameter (state, ParamID::filterKeyTrack);
    unisonVoices    = getRawParameter (state, ParamID::unisonVoices);
    unisonDetune    = getRawParameter (state, ParamID::unisonDetune);
    unisonWidth     = getRawParameter (state, ParamID::unisonWidth);
    voiceSpread     = getRawParameter (state, ParamID::voiceSpread);
    unisonPhase     = getRawParameter (state, ParamID::unisonPhase);
    subWave         = getRawParameter (state, ParamID::subWave);
    subOctave       = getRawParameter (state, ParamID::subOctave);
    subMix          = getRawParameter (state, ParamID::subMix);

    // Voice Spread: this voice's fixed character, and each copy's, drawn once from the voice's index
    juce::Random character (voiceIndex * 1000003 + 17);
    auto nextOffset = [&character] { return character.nextFloat() * 2.0f - 1.0f; };   // -1..+1
    spreadEnv = nextOffset();

    for (size_t k = 0; k < copies.size(); ++k)
    {
        copies[k].spreadPitch  = nextOffset();
        copies[k].spreadCutoff = nextOffset();

        if (k > 0)   // copy 0 keeps the oscillator's own noise
        {
            copies[k].osc1.setNoiseSeed (voiceIndex * 100 + (int) k * 2);
            copies[k].osc2.setNoiseSeed (voiceIndex * 100 + (int) k * 2 + 1);
        }
    }
}

void SynthVoice::prepare (double sampleRate, int maxBlockSize)
{
    ampEnv.setSampleRate (sampleRate);
    filterEnv.setSampleRate (sampleRate);
    smoothedCutoff.reset (sampleRate, 0.02);   // avoids zipper noise when the Cutoff knob is turned
    smoothedMix.reset (sampleRate, 0.02);      // same for the Osc 2 Mix knob
    smoothedLevel.reset (sampleRate, 0.005);   // a Mono note with a new velocity changes level without a click
    smoothedDrive.reset (sampleRate, 0.02);
    smoothedSlope.reset (sampleRate, 0.02);
    smoothedKeyTrack.reset (sampleRate, 0.02);
    smoothedWidth.reset (sampleRate, 0.02);
    smoothedDetune.reset (sampleRate, 0.02);
    smoothedSpread.reset (sampleRate, 0.02);
    smoothedSub.reset (sampleRate, 0.02);
    subStage1.reset();
    subStage2.reset();

    for (auto& copy : copies)
    {
        copy.stage1.reset();
        copy.stage2.reset();
    }

    voiceBuffer.setSize (2, maxBlockSize);

    declickCoeff  = (float) std::exp (-1.0 / (0.003 * sampleRate));   // fades to about 1 % in 15 ms
    declickOffset = {};
    lastOutput    = {};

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
        setUpUnison();   // the number of copies changes only here, so a sounding note never gains or loses one
        vibratoPhase = 0.0;
        vibratoDepth.setCurrentAndTargetValue (modWheel * maxVibratoSemitones);
        updateParameters();
        smoothedCutoff.setCurrentAndTargetValue (getCutoffTarget());   // no slide from the previous note's cutoff
        smoothedMix.setCurrentAndTargetValue (osc2Mix->load());
        smoothedDrive.setCurrentAndTargetValue (filterDrive->load());
        smoothedKeyTrack.setCurrentAndTargetValue (filterKeyTrack->load());
        smoothedSlope.setCurrentAndTargetValue (smoothedSlope.getTargetValue());
        smoothedWidth.setCurrentAndTargetValue (unisonWidth->load());
        smoothedDetune.setCurrentAndTargetValue (unisonDetune->load() / 100.0f);
        smoothedSpread.setCurrentAndTargetValue (voiceSpread->load());
        smoothedSub.setCurrentAndTargetValue (subMix->load());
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

        // When continuing, the envelopes attack from the level they're at, so there's no click
        ampEnv.noteOn();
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

// A fresh note: as many copies as Unison Voices asks for, spread evenly in pitch (-1..+1 times Detune) and
// across the stereo field (times Width). Neighbours in pitch go to opposite sides, so the sound is wide at any
// setting. One copy plays alone in the centre, from the start of its cycle: the voice as before 1.3.0.
// More copies start at random points in their cycles (Phase: Random), which sounds even and smooth, or all at the
// start (Sync): they add up at the attack and in the low end, for punch. A sounding note (Mono, Legato) keeps going.
void SynthVoice::setUpUnison()
{
    numCopies = juce::jlimit (1, maxUnison, (int) unisonVoices->load());
    copyGain  = 1.0f / std::sqrt ((float) numCopies);
    const bool inSync = numCopies == 1 || (int) unisonPhase->load() == UnisonPhase::syncedStart;

    for (int k = 0; k < numCopies; ++k)
    {
        auto& copy = copies[(size_t) k];
        const int panPosition = (k % 2 == 0) ? k / 2 : numCopies - 1 - k / 2;   // 0, N-1, 1, N-2, ...

        copy.detuneSlot = numCopies == 1 ? 0.0f : -1.0f + 2.0f * (float) k / (float) (numCopies - 1);
        copy.panSlot    = numCopies == 1 ? 0.0f : -1.0f + 2.0f * (float) panPosition / (float) (numCopies - 1);

        if (inSync)
        {
            copy.osc1.reset();
            copy.osc2.reset();
        }
        else
        {
            copy.osc1.reset (random.nextDouble());
            copy.osc2.reset (random.nextDouble());
        }

        copy.stage1.reset();
        copy.stage2.reset();
    }

    // The sub always starts at the start of its cycle: the same punch on every note
    subOsc.reset();
    subStage1.reset();
    subStage2.reset();
}

// Each copy's pitch and cutoff ratio, from Detune and Voice Spread (once per block)
void SynthVoice::updateCopyOffsets (float detuneSemitones, float spread)
{
    for (int k = 0; k < numCopies; ++k)
    {
        auto& copy = copies[(size_t) k];
        const float semitones = detuneSemitones * copy.detuneSlot + spread * maxSpreadSemitones * copy.spreadPitch;
        copy.pitchRatio  = juce::exactlyEqual (semitones, 0.0f) ? 1.0 : std::exp2 ((double) semitones / 12.0);
        copy.cutoffRatio = juce::exactlyEqual (spread, 0.0f) ? 1.0f : std::exp2 (spread * maxSpreadOctaves * copy.spreadCutoff);
    }

    // The sub takes copy 0's Voice Spread pitch offset (without Detune): with one copy it stays exactly under Osc 1
    const float subSemitones = spread * maxSpreadSemitones * copies[0].spreadPitch;
    subPitchRatio = juce::exactlyEqual (subSemitones, 0.0f) ? 1.0 : std::exp2 ((double) subSemitones / 12.0);
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        noteReleased = true;
        ampEnv.noteOff();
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
        ampEnv.reset();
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
    voiceBuffer.setSize (2, numSamples, false, false, true);
    auto* left  = voiceBuffer.getWritePointer (0);
    auto* right = voiceBuffer.getWritePointer (1);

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

    // Unison copies: their pitch and cutoff offsets move once per block (Detune and Spread are slow knobs)
    smoothedDetune.setTargetValue (unisonDetune->load() / 100.0f);
    smoothedSpread.setTargetValue (voiceSpread->load());
    smoothedWidth.setTargetValue (unisonWidth->load());
    updateCopyOffsets (smoothedDetune.skip (numSamples), smoothedSpread.skip (numSamples));

    // The 24 dB slope's second stage: flat (no resonance peak), at the same cutoff as the first
    const float secondStageR2 = static_cast<float> (1.0 / secondStageQ);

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

        // Pitch = note or glide + pitch bend + vibrato + LFO + pitch envelope (each copy then adds its own offset)
        const double semitones  = currentNote - 69.0 + bendSemitones + vibrato + lfoSemitones + pitchEnv;   // from A4
        const double increment  = 440.0 * std::exp2 (semitones / 12.0) / sampleRate;

        const float mix   = smoothedMix.getNextValue();
        const float level = smoothedLevel.getNextValue();
        const float drive = smoothedDrive.getNextValue();
        const float slope = smoothedSlope.getNextValue();
        const float width = smoothedWidth.getNextValue();

        // Filter cutoff = knob value (lowered for softer notes by Velocity), moved by the filter envelope, LFO
        // and key tracking (in octaves; Key Track follows the note and its glide, not bends or vibrato).
        // Copies at this cutoff share one set of coefficients; Voice Spread moves each copy's a little.
        const float keyOctaves = smoothedKeyTrack.getNextValue() * (float) ((currentNote - keyTrackCentre) / 12.0);
        const float cutoffHz   = smoothedCutoff.getNextValue()
                               * std::exp2 (filterEnv.getNextSample() * envOctaves + (float) lfoOctaves + keyOctaves);

        SvfCoefficients shared1, shared2;
        shared1.set ((double) juce::jlimit (20.0f, maxCutoff, cutoffHz), sampleRate, filterResonance);
        shared2.set (shared1.g, secondStageR2);

        float sumLeft = 0.0f, sumRight = 0.0f;
        const SvfCoefficients* copy0Coeffs1 = &shared1;   // the sub's filter: set like copy 0's
        const SvfCoefficients* copy0Coeffs2 = &shared2;

        for (int k = 0; k < numCopies; ++k)
        {
            auto& copy = copies[(size_t) k];
            const double increment1 = increment * copy.pitchRatio;
            const double increment2 = increment1 * osc2Ratio;   // Osc 2: shifted by octave/semi/detune

            const SvfCoefficients* coeffs1 = &shared1;
            const SvfCoefficients* coeffs2 = &shared2;
            if (! juce::exactlyEqual (copy.cutoffRatio, 1.0f))
            {
                copy.coeffs1.set ((double) juce::jlimit (20.0f, maxCutoff, cutoffHz * copy.cutoffRatio), sampleRate, filterResonance);
                copy.coeffs2.set (copy.coeffs1.g, secondStageR2);
                coeffs1 = &copy.coeffs1;
                coeffs2 = &copy.coeffs2;

                if (k == 0)
                {
                    copy0Coeffs1 = coeffs1;
                    copy0Coeffs2 = coeffs2;
                }
            }

            // 1. Oscillators, crossfaded by Mix
            float sample = (float) copy.osc1.getSample (waveform1, increment1, clampWidth (width1 + lfoWidth));

            if (mix > 0.0f)   // skip Osc 2 entirely while it's not heard
                sample += mix * ((float) copy.osc2.getSample (waveform2, increment2, clampWidth (width2 + lfoWidth)) - sample);

            sample *= level;

            // 2. Drive, after velocity: harder notes drive harder
            if (drive > 0.0f)
                sample = saturate (sample, drive);

            // 3. Filter. 24 dB: a second stage after the first. It always runs, so switching Slope crossfades without a click.
            const float stage1 = copy.stage1.process (sample, *coeffs1, svfType);
            float stage2 = copy.stage2.process (stage1, *coeffs2, svfType);
            if (bandPass)
                stage2 *= secondStageBandGain;

            const float filtered = stage1 + slope * (stage2 - stage1);

            // 4. Pan: the far side fades out, the near side stays at full level (one copy in the centre: unchanged)
            const float pan = width * copy.panSlot;
            sumLeft  += filtered * (pan > 0.0f ? 1.0f - pan : 1.0f);
            sumRight += filtered * (pan < 0.0f ? 1.0f + pan : 1.0f);

            copy.osc1.advance (increment1);
            copy.osc2.advance (increment2);   // keeps running even when Mix is 0, so turning Mix up mid-note doesn't click
        }

        float copiesLeft  = sumLeft  * copyGain;
        float copiesRight = sumRight * copyGain;

        // Sub-oscillator: its own drive and filter, in the centre. Skipped while it's off; its phase keeps running.
        const double subIncrement = increment * subPitchRatio * subRatio;
        const float  sub = smoothedSub.getNextValue();
        if (sub > 0.0f)
        {
            float subSample = sub * level * (float) subOsc.getSample (subShape, subIncrement, 0.5);
            if (drive > 0.0f)
                subSample = saturate (subSample, drive);

            const float subStage1Out = subStage1.process (subSample, *copy0Coeffs1, svfType);
            float subStage2Out = subStage2.process (subStage1Out, *copy0Coeffs2, svfType);
            if (bandPass)
                subStage2Out *= secondStageBandGain;

            const float subFiltered = subStage1Out + slope * (subStage2Out - subStage1Out);
            copiesLeft  += subFiltered;
            copiesRight += subFiltered;
        }
        subOsc.advance (subIncrement);

        // 5. Amp envelope (and LFO tremolo)
        const float amp = ampEnv.getNextSample();
        left[i]  = copiesLeft  * amp * (float) lfoGain + declickOffset[0];
        right[i] = copiesRight * amp * (float) lfoGain + declickOffset[1];
        declickOffset[0] *= declickCoeff;
        declickOffset[1] *= declickCoeff;

        vibratoPhase += vibratoIncrement;
        if (vibratoPhase >= 1.0)
            vibratoPhase -= 1.0;
    }

    if (numSamples > 0)
        lastOutput = { left[numSamples - 1], right[numSamples - 1] };

    // 6. Mix into the output buffer: left and right, or both averaged for a mono output
    addToOutput (output, startSample, numSamples);

    if (! ampEnv.isActive())
        clearCurrentNote();      // the note has faded out, the voice is free again
}

void SynthVoice::addToOutput (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    if (output.getNumChannels() == 1)
    {
        output.addFrom (0, startSample, voiceBuffer, 0, 0, numSamples, 0.5f);
        output.addFrom (0, startSample, voiceBuffer, 1, 0, numSamples, 0.5f);
        return;
    }

    for (int ch = 0; ch < output.getNumChannels(); ++ch)
        output.addFrom (ch, startSample, voiceBuffer, juce::jmin (ch, 1), 0, numSamples);
}

// A free voice whose note was cut off: only the fade-out of its last level (if any is left)
void SynthVoice::renderDeclickOnly (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    if (std::abs (declickOffset[0]) < 1.0e-6f && std::abs (declickOffset[1]) < 1.0e-6f)
    {
        declickOffset = lastOutput = {};
        return;
    }

    voiceBuffer.setSize (2, numSamples, false, false, true);
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* data = voiceBuffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            data[i] = declickOffset[(size_t) ch];
            declickOffset[(size_t) ch] *= declickCoeff;
        }
    }

    addToOutput (output, startSample, numSamples);
    lastOutput = declickOffset;
}

void SynthVoice::updateParameters()
{
    // A new curve waits until the envelope is silent (see Envelope)
    ampEnv.setCurve ((int) ampEnvCurve->load());
    filterEnv.setCurve ((int) filterEnvCurve->load());
    // Voice Spread: this voice's envelopes run a little faster or slower (exactly 1 at Spread 0)
    const float t = 1.0f + voiceSpread->load() * maxSpreadEnvTime * spreadEnv;
    ampEnv.setParameters    ({ attack->load() * t,       decay->load() * t,       sustain->load(),       release->load() * t });
    filterEnv.setParameters ({ filterAttack->load() * t, filterDecay->load() * t, filterSustain->load(), filterRelease->load() * t });

    smoothedCutoff.setTargetValue (getCutoffTarget());
    filterResonance = resonance->load();
    smoothedDrive.setTargetValue (filterDrive->load());
    smoothedKeyTrack.setTargetValue (filterKeyTrack->load());
    smoothedSlope.setTargetValue ((int) filterSlope->load() == FilterSlope::db24 ? 1.0f : 0.0f);

    // Switching type keeps the filter's state: the output just comes from a different tap
    const int type = (int) filterType->load();
    svfType  = type == FilterType::highPass ? Svf::Type::highPass : type == FilterType::bandPass ? Svf::Type::bandPass : Svf::Type::lowPass;
    bandPass = type == FilterType::bandPass;

    waveform1 = (int) wave->load();
    width1    = pulseWidth->load();

    waveform2 = (int) osc2Wave->load();
    width2    = osc2PulseWidth->load();
    osc2Ratio = std::exp2 ((osc2Octave->load() * 12.0 + osc2Semi->load() + osc2Detune->load() / 100.0) / 12.0);
    smoothedMix.setTargetValue (osc2Mix->load());

    subShape = (int) subWave->load() == SubWave::sine ? Waveform::sine : Waveform::square;
    subRatio = (int) subOctave->load() == SubOctave::down2 ? 0.25 : 0.5;
    smoothedSub.setTargetValue (subMix->load());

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
