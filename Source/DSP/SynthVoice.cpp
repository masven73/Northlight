#include "DSP/SynthVoice.h"
#include "Parameters.h"

SynthVoice::SynthVoice (const VoiceParameters& parameters, const float& modWheelSource, const double& tempoSource,
                        int voiceIndex)
    : params (parameters), modWheel (modWheelSource), tempo (tempoSource), random ((voiceIndex + 1) * 7919)
{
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
    smoothedRing.reset (sampleRate, 0.02);
    smoothedFm.reset (sampleRate, 0.02);
    fmCoeff = 1.0f - (float) std::exp (-1.0 / (0.002 * sampleRate));
    dcCoeff = 1.0f - (float) std::exp (-juce::MathConstants<double>::twoPi * 5.0 / sampleRate);   // 5 Hz: below any note
    smoothedLevel.reset (sampleRate, 0.005);   // a Mono note with a new velocity changes level without a click
    smoothedDrive.reset (sampleRate, 0.02);
    smoothedSlope.reset (sampleRate, 0.02);
    smoothedKeyTrack.reset (sampleRate, 0.02);
    smoothedWidth.reset (sampleRate, 0.02);
    smoothedDetune.reset (sampleRate, 0.02);
    smoothedSpread.reset (sampleRate, 0.02);
    smoothedSub.reset (sampleRate, 0.02);
    subFilter.reset();

    for (auto& copy : copies)
        copy.filter.reset();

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
        smoothedMix.setCurrentAndTargetValue (params.osc2Mix->load());
        smoothedRing.setCurrentAndTargetValue (params.osc2Ring->load());
        smoothedFm.setCurrentAndTargetValue (params.osc2Fm->load());
        fmLevel = -1.0f;
        smoothedDrive.setCurrentAndTargetValue (params.filterDrive->load());
        smoothedKeyTrack.setCurrentAndTargetValue (params.filterKeyTrack->load());
        smoothedSlope.setCurrentAndTargetValue (smoothedSlope.getTargetValue());
        smoothedWidth.setCurrentAndTargetValue (params.unisonWidth->load());
        smoothedDetune.setCurrentAndTargetValue (params.unisonDetune->load() / 100.0f);
        smoothedSpread.setCurrentAndTargetValue (params.voiceSpread->load());
        smoothedSub.setCurrentAndTargetValue (params.subMix->load());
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

        // The pitch envelope too (a legato note keeps sliding where it is). With an Attack it rises from 0, or from
        // where it is when the sound continues; without one it starts at the top.
        pitchEnvRising = params.pitchEnvAttack->load() >= 0.0005f;
        if (! pitchEnvRising)
            pitchEnvLevel = 1.0;
        else if (! continuing)
            pitchEnvLevel = 0.0;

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
    const double seconds = params.glideTime->load();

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
// start (Same): they add up at the attack and in the low end, for punch. A sounding note (Mono, Legato) keeps going.
void SynthVoice::setUpUnison()
{
    numCopies = juce::jlimit (1, maxUnison, (int) params.unisonVoices->load());
    copyGain  = 1.0f / std::sqrt ((float) numCopies);
    const bool inSync = numCopies == 1 || (int) params.unisonPhase->load() == UnisonPhase::syncedStart;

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

        copy.filter.reset();
        copy.dcLevel = 0.0f;
    }

    // The sub always starts at the start of its cycle: the same punch on every note
    subOsc.reset();
    subFilter.reset();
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

    const auto   block      = getBlockModulation();
    const double sampleRate = block.sampleRate;
    const float  maxCutoff  = (float) sampleRate * 0.45f;

    // Unison copies: their pitch and cutoff offsets move once per block (Detune and Spread are slow knobs)
    smoothedDetune.setTargetValue (params.unisonDetune->load() / 100.0f);
    smoothedSpread.setTargetValue (params.voiceSpread->load());
    smoothedWidth.setTargetValue (params.unisonWidth->load());
    updateCopyOffsets (smoothedDetune.skip (numSamples), smoothedSpread.skip (numSamples));

    // Everything per sample, so pitch and filter sweeps are smooth
    for (int i = 0; i < numSamples; ++i)
    {
        const auto mod = getNextModulation (block);

        const float mix   = smoothedMix.getNextValue();
        const float ring  = smoothedRing.getNextValue();
        const float level = smoothedLevel.getNextValue();
        const float width = smoothedWidth.getNextValue();

        VoiceFilter::Settings filterSettings;
        filterSettings.type     = svfType;
        filterSettings.bandPass = bandPass;
        filterSettings.drive    = smoothedDrive.getNextValue();   // after velocity: harder notes drive harder
        filterSettings.slope    = smoothedSlope.getNextValue();

        // Copies at this cutoff share one set of coefficients; Voice Spread moves each copy's a little
        VoiceFilter::Coefficients shared;
        shared.set ((double) juce::jlimit (20.0f, maxCutoff, mod.cutoffHz), sampleRate, filterResonance);

        float sumLeft = 0.0f, sumRight = 0.0f;
        const VoiceFilter::Coefficients* copy0Coeffs = &shared;   // the sub's filter: set like copy 0's

        for (int k = 0; k < numCopies; ++k)
        {
            auto& copy = copies[(size_t) k];
            const double increment1 = mod.increment * copy.pitchRatio;
            const double increment2 = increment1 * osc2Ratio * mod.osc2Shift;   // Osc 2: shifted by octave/semi/detune

            const VoiceFilter::Coefficients* coeffs = &shared;
            if (! juce::exactlyEqual (copy.cutoffRatio, 1.0f))
            {
                copy.coeffs.set ((double) juce::jlimit (20.0f, maxCutoff, mod.cutoffHz * copy.cutoffRatio), sampleRate, filterResonance);
                coeffs = &copy.coeffs;

                if (k == 0)
                    copy0Coeffs = coeffs;
            }

            // 1. Oscillators, crossfaded by Mix
            const float sample = getOscillators (copy, increment1, increment2, mod.lfoWidth, mix, ring, mod.fm);

            // 2. Velocity, then drive and filter
            const float filtered = copy.filter.process (sample * level, *coeffs, filterSettings);

            // 3. Pan: the far side fades out, the near side stays at full level (one copy in the centre: unchanged)
            const float pan = width * copy.panSlot;
            sumLeft  += filtered * (pan > 0.0f ? 1.0f - pan : 1.0f);
            sumRight += filtered * (pan < 0.0f ? 1.0f + pan : 1.0f);
        }

        float copiesLeft  = sumLeft  * copyGain;
        float copiesRight = sumRight * copyGain;

        // Sub-oscillator: its own drive and filter, in the centre. Skipped while it's off; its phase keeps running.
        const double subIncrement = mod.increment * subPitchRatio * subRatio;
        const float  sub = smoothedSub.getNextValue();
        if (sub > 0.0f)
        {
            const float subFiltered = subFilter.process (sub * level * (float) subOsc.getSample (subShape, subIncrement, 0.5),
                                                         *copy0Coeffs, filterSettings);
            copiesLeft  += subFiltered;
            copiesRight += subFiltered;
        }
        subOsc.advance (subIncrement);

        // 4. Amp envelope (and LFO tremolo)
        const float amp = ampEnv.getNextSample();
        left[i]  = copiesLeft  * amp * (float) mod.lfoGain + declickOffset[0];
        right[i] = copiesRight * amp * (float) mod.lfoGain + declickOffset[1];
        declickOffset[0] *= declickCoeff;
        declickOffset[1] *= declickCoeff;
    }

    if (numSamples > 0)
        lastOutput = { left[numSamples - 1], right[numSamples - 1] };

    // 5. Mix into the output buffer: left and right, or both averaged for a mono output
    addToOutput (output, startSample, numSamples);

    if (! ampEnv.isActive())
        clearCurrentNote();      // the note has faded out, the voice is free again
}

// One sample of a copy's two oscillators, crossfaded by Mix, and their step to the next sample.
float SynthVoice::getOscillators (Copy& copy, double increment1, double increment2, double lfoWidth, float mix, float ring, float fm)
{
    const double pulse1 = clampWidth (width1 + lfoWidth), pulse2 = clampWidth (width2 + lfoWidth);
    float osc1 = 0.0f, osc2 = 0.0f;

    // FM: Osc 2 pushes Osc 1's phase back and forth. The phase Osc 1 counts itself isn't touched, so its pitch, and the
    // sync below, stay exact. (Read before Osc 2 moves on.)
    double push = 0.0, pushedIncrement = increment1;
    if (fm > 0.0f && waveform2 != Waveform::noise)
    {
        constexpr double twoPi = juce::MathConstants<double>::twoPi;
        double depth = maxFmCycles * fm * fm;   // squared: fine steps at the bottom of the knob

        // High notes get less, so the modulated frequency stays below half the sample rate and doesn't alias
        depth = juce::jmin (depth, juce::jmax (0.0, 0.45 - increment1) / (twoPi * increment2));

        const auto modulation = copy.osc2.getModulation (waveform2, pulse2);
        push            = depth * modulation.push;
        pushedIncrement = increment1 + depth * modulation.slope * increment2;
    }

    // Osc 2. It keeps running even when Mix is 0, so turning Mix up mid-note doesn't click.
    if (osc2Synced)
    {
        osc2 = (float) copy.osc2.getSyncedSampleAndAdvance (waveform2, increment2, pulse2, copy.osc1.getTimeToNextCycle (increment1));
    }
    else
    {
        if (mix > 0.0f || fm > 0.0f)   // skipped entirely while it's not heard
            osc2 = (float) copy.osc2.getSample (waveform2, increment2, pulse2);
        copy.osc2.advance (increment2);
    }

    if (fm > 0.0f)
    {
        if (waveform2 == Waveform::noise)
            push = maxFmCycles * fm * fm * maxNoiseFm * osc2;   // no cycle to follow: the noise itself moves the phase

        osc1 = (float) copy.osc1.getSampleWithOffset (waveform1, push, pushedIncrement, pulse1);
    }
    else
    {
        osc1 = (float) copy.osc1.getSample (waveform1, increment1, pulse1);
    }
    copy.osc1.advance (increment1);

    float sample = osc1;
    if (mix > 0.0f)
    {
        if (ring > 0.0f)
            osc2 += ring * (osc1 * osc2 - osc2);

        sample += mix * (osc2 - sample);
    }

    // Sync, ring modulation and FM can shift the wave off centre (two equal squares multiplied are a constant 1). That
    // isn't heard, but takes headroom and thumps with the envelope: follow the shift slowly and take it out.
    const bool canShift = fm > 0.0f || (mix > 0.0f && (osc2Synced || ring > 0.0f));
    if (canShift || ! juce::exactlyEqual (copy.dcLevel, 0.0f))
    {
        copy.dcLevel += dcCoeff * ((canShift ? sample : 0.0f) - copy.dcLevel);
        if (! canShift && std::abs (copy.dcLevel) < 1.0e-6f)
            copy.dcLevel = 0.0f;

        sample -= copy.dcLevel;
    }

    return sample;
}

SynthVoice::BlockModulation SynthVoice::getBlockModulation()
{
    BlockModulation block;
    block.sampleRate       = getSampleRate();
    block.bendSemitones    = pitchWheel * params.bendRange->load();
    block.vibratoIncrement = params.vibRate->load() / block.sampleRate;
    vibratoDepth.setTargetValue (modWheel * maxVibratoSemitones);

    block.envOctaves = params.filterEnvAmount->load();

    // LFO speed: the Rate knob, or synced to a note length at the host's tempo
    const int    lfoDivision = (int) params.lfoSync->load();
    const double lfoHz       = lfoDivision != SyncDivision::off ? SyncDivision::getHz (lfoDivision, tempo) : (double) params.lfoRate->load();
    block.lfoIncrement = lfoHz / block.sampleRate;
    block.lfoDepth     = params.lfoDepth->load();
    block.lfoTarget    = (int) params.lfoTarget->load();

    // Pitch envelope: exponential, down to 1 % of Amount after the Decay time (an analog kick drum's quick drop)
    block.pitchEnvSemitones = params.pitchEnvAmount->load();
    block.pitchEnvCoeff     = std::exp (std::log (0.01) / (juce::jmax (0.001, (double) params.pitchEnvDecay->load()) * block.sampleRate));

    const double pitchEnvAttack = params.pitchEnvAttack->load();
    block.pitchEnvRise   = pitchEnvAttack >= 0.0005 ? 1.0 / (pitchEnvAttack * block.sampleRate) : 1.0;
    block.pitchEnvTarget = (int) params.pitchEnvTarget->load();
    return block;
}

SynthVoice::SampleModulation SynthVoice::getNextModulation (const BlockModulation& block)
{
    SampleModulation mod;

    // LFO: -depth..+depth, sent to one target
    const double lfoValue  = lfo.getNextSample (block.lfoIncrement);
    const double lfoAmount = lfoValue * block.lfoDepth;
    const int    target    = block.lfoTarget;

    const double lfoSemitones = target == LfoTarget::pitch  ? lfoAmount * maxLfoSemitones : 0.0;
    const double lfoOctaves   = target == LfoTarget::cutoff ? lfoAmount * maxLfoOctaves   : 0.0;
    mod.lfoWidth = target == LfoTarget::pulseWidth ? lfoAmount * maxLfoWidth : 0.0;
    mod.lfoGain  = target == LfoTarget::volume ? 1.0 - block.lfoDepth * 0.5 * (1.0 - lfoValue) : 1.0;   // dips, never boosts

    if (glideSamplesLeft > 0)
    {
        currentNote += glideStep;
        if (--glideSamplesLeft == 0)
            currentNote = targetNote;   // exactly on pitch, no rounding drift
    }

    const double vibrato  = std::sin (juce::MathConstants<double>::twoPi * vibratoPhase) * vibratoDepth.getNextValue();
    const double envelope = block.pitchEnvSemitones * pitchEnvLevel;
    const double pitchEnv = block.pitchEnvTarget == PitchEnvTarget::bothOscs ? envelope : 0.0;

    if (pitchEnvRising)
    {
        pitchEnvLevel  = juce::jmin (1.0, pitchEnvLevel + block.pitchEnvRise);
        pitchEnvRising = pitchEnvLevel < 1.0;
    }
    else
    {
        pitchEnvLevel = pitchEnvLevel > 1.0e-6 ? pitchEnvLevel * block.pitchEnvCoeff : 0.0;   // 0 once done (no denormals)
    }

    vibratoPhase += block.vibratoIncrement;
    if (vibratoPhase >= 1.0)
        vibratoPhase -= 1.0;

    // Pitch = note or glide + pitch bend + vibrato + LFO + pitch envelope (each copy then adds its own offset)
    const double semitones = currentNote - 69.0 + block.bendSemitones + vibrato + lfoSemitones + pitchEnv;   // from A4
    mod.increment = 440.0 * std::exp2 (semitones / 12.0) / block.sampleRate;

    // Osc 2 alone: moves against Osc 1, or changes the tone when it is synced
    const double osc2Semitones = (target == LfoTarget::osc2Pitch ? lfoAmount * maxLfoSemitones : 0.0)
                               + (block.pitchEnvTarget == PitchEnvTarget::osc2 ? envelope : 0.0);
    if (! juce::exactlyEqual (osc2Semitones, 0.0))
        mod.osc2Shift = std::exp2 (osc2Semitones / 12.0);

    // FM amount, lightly smoothed (about 2 ms): a retriggered envelope jumps, and FM turns a jump into a click
    const double fmOffset = (target == LfoTarget::fm ? lfoAmount * maxLfoFm : 0.0)
                          + (block.pitchEnvTarget == PitchEnvTarget::fm ? envelope / pitchEnvSemitonesForFullFm : 0.0);
    const float  fmTarget = juce::jlimit (0.0f, 1.0f, smoothedFm.getNextValue() + (float) fmOffset);
    fmLevel = fmLevel < 0.0f ? fmTarget : fmLevel + fmCoeff * (fmTarget - fmLevel);
    if (fmLevel < 1.0e-5f)
        fmLevel = 0.0f;
    mod.fm = fmLevel;

    // Filter cutoff = knob value (lowered for softer notes by Velocity), moved by the filter envelope, LFO
    // and key tracking (in octaves; Key Track follows the note and its glide, not bends or vibrato).
    const float keyOctaves = smoothedKeyTrack.getNextValue() * (float) ((currentNote - keyTrackCentre) / 12.0);
    mod.cutoffHz = smoothedCutoff.getNextValue()
                 * std::exp2 (filterEnv.getNextSample() * block.envOctaves + (float) lfoOctaves + keyOctaves);
    return mod;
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
    ampEnv.setCurve ((int) params.ampEnvCurve->load());
    filterEnv.setCurve ((int) params.filterEnvCurve->load());
    // Voice Spread: this voice's envelopes run a little faster or slower (exactly 1 at Spread 0)
    const float t = 1.0f + params.voiceSpread->load() * maxSpreadEnvTime * spreadEnv;
    ampEnv.setParameters    ({ params.attack->load() * t,       params.decay->load() * t,       params.sustain->load(),       params.release->load() * t });
    filterEnv.setParameters ({ params.filterAttack->load() * t, params.filterDecay->load() * t, params.filterSustain->load(), params.filterRelease->load() * t });

    smoothedCutoff.setTargetValue (getCutoffTarget());
    filterResonance = params.resonance->load();
    smoothedDrive.setTargetValue (params.filterDrive->load());
    smoothedKeyTrack.setTargetValue (params.filterKeyTrack->load());
    smoothedSlope.setTargetValue ((int) params.filterSlope->load() == FilterSlope::db24 ? 1.0f : 0.0f);

    // Switching type keeps the filter's state: the output just comes from a different tap
    const int type = (int) params.filterType->load();
    svfType  = type == FilterType::highPass ? Svf::Type::highPass : type == FilterType::bandPass ? Svf::Type::bandPass : Svf::Type::lowPass;
    bandPass = type == FilterType::bandPass;

    waveform1 = (int) params.wave->load();
    width1    = params.pulseWidth->load();

    waveform2 = (int) params.osc2Wave->load();
    width2    = params.osc2PulseWidth->load();
    osc2Ratio = std::exp2 ((params.osc2Octave->load() * 12.0 + params.osc2Semi->load() + params.osc2Detune->load() / 100.0) / 12.0);
    smoothedMix.setTargetValue (params.osc2Mix->load());
    osc2Synced = params.osc2Sync->load() > 0.5f;
    smoothedRing.setTargetValue (params.osc2Ring->load());
    smoothedFm.setTargetValue (params.osc2Fm->load());

    subShape = (int) params.subWave->load() == SubWave::sine ? Waveform::sine : Waveform::square;
    subRatio = (int) params.subOctave->load() == SubOctave::down2 ? 0.25 : 0.5;
    smoothedSub.setTargetValue (params.subMix->load());

    lfo.setShape ((int) params.lfoShape->load());
}

// Cutoff knob, lowered for softer notes: at Velocity 100 % the hardest note plays at the knob's value
// and the softest 4 octaves below it. At Velocity 0 every note plays at the knob's value.
float SynthVoice::getCutoffTarget() const
{
    return params.cutoff->load() * std::exp2 (params.filterVelocity->load() * maxVelocityOctaves * (noteVelocity - 1.0f));
}

// Note level from velocity, set when the note starts. Amp Velocity 100 %: the level is the velocity
// (as in 1.0.0); 0 %: every note plays at full level; in between, soft notes are less quiet.
float SynthVoice::getLevel (float velocity) const
{
    const float sensitivity = params.ampVelocity->load();
    return sensitivity >= 1.0f ? velocity   // exactly the 1.0.0 level, no rounding difference
                               : 1.0f - sensitivity * (1.0f - velocity);
}
