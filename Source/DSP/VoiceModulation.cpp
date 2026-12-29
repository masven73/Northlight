#include "DSP/VoiceModulation.h"

VoiceModulation::VoiceModulation (const VoiceParameters& parameters, const float& modWheelSource, const LfoClocks& lfoClockSource)
    : params (parameters), modWheel (modWheelSource), lfoClocks (lfoClockSource)
{
}

void VoiceModulation::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;

    // The wheel only has 128 steps: smooth it so vibrato depth changes don't step
    vibratoDepth.reset (sampleRate, 0.05);

    smoothedFm.reset (sampleRate, 0.02);
    fmCoeff = 1.0f - (float) std::exp (-1.0 / (0.002 * sampleRate));

    lfoFadeCoeff = 1.0 - std::exp (-1.0 / (0.004 * sampleRate));
    for (auto& voiceLfo : lfos)
        voiceLfo.lfo.prepare (sampleRate);
}

// Glide: a straight line in semitones from this voice's previous pitch, taking the Glide time
// whatever the interval. Off (or nothing to glide from): the pitch jumps.
void VoiceModulation::startGlide (int midiNote, bool allowGlide)
{
    targetNote = midiNote;
    const double seconds = params.glideTime->load();

    if (allowGlide && currentNote >= 0.0 && seconds > 0.0 && ! juce::exactlyEqual (currentNote, targetNote))
    {
        glideSamplesLeft = juce::jmax (1, juce::roundToInt (seconds * sampleRate));
        glideStep        = (targetNote - currentNote) / glideSamplesLeft;
    }
    else
    {
        currentNote      = targetNote;
        glideSamplesLeft = 0;
    }
}

void VoiceModulation::startSound()
{
    updateParameters();   // so the LFOs start with the current shape

    vibratoPhase = 0.0;
    vibratoDepth.setCurrentAndTargetValue (modWheel * maxVibratoSemitones);
    smoothedFm.setCurrentAndTargetValue (params.osc2Fm->load());
    fmLevel = -1.0f;
}

void VoiceModulation::restart (bool continuing)
{
    // The LFOs restart with every note, so each note wobbles the same way. With Free on they don't: a new note
    // joins the clock all notes share.
    for (size_t i = 0; i < lfos.size(); ++i)
    {
        auto& voiceLfo = lfos[i];
        if (params.lfos[i].freeRun->load() <= 0.5f)
            voiceLfo.lfo.reset();
        else if (! continuing)
            voiceLfo.lfo.startAt (lfoClocks[i].getPosition());

        voiceLfo.fade = params.lfos[i].fadeIn->load() >= shortestTime ? 0.0 : 1.0;
        if (! continuing)
            voiceLfo.fadeLevel = voiceLfo.fade;
    }

    // The pitch envelope too (a legato note keeps sliding where it is). With an Attack it rises from 0, or from
    // where it is when the sound continues; without one it starts at the top.
    pitchEnvRising = params.pitchEnvAttack->load() >= shortestTime;
    if (! pitchEnvRising)
        pitchEnvLevel = 1.0;
    else if (! continuing)
        pitchEnvLevel = 0.0;
}

void VoiceModulation::updateParameters()
{
    for (size_t i = 0; i < lfos.size(); ++i)
        lfos[i].lfo.setShape ((int) params.lfos[i].shape->load());

    smoothedFm.setTargetValue (params.osc2Fm->load());
}

void VoiceModulation::startBlock()
{
    updateParameters();

    block.bendSemitones    = pitchWheel * params.bendRange->load();
    block.vibratoIncrement = params.vibRate->load() / sampleRate;
    vibratoDepth.setTargetValue (modWheel * maxVibratoSemitones);

    for (size_t i = 0; i < lfos.size(); ++i)
    {
        const auto& p = params.lfos[i];
        const double fadeSeconds = p.fadeIn->load();
        block.lfos[i].increment = lfoClocks[i].getIncrement();
        block.lfos[i].depth     = p.depth->load();
        block.lfos[i].fadeStep  = fadeSeconds >= shortestTime ? 1.0 / (fadeSeconds * sampleRate) : 1.0;
        block.lfos[i].target    = (int) p.target->load();

        // Switched while a note sounds: Free moves it to the shared clock, and off lets it run on from there
        if (p.freeRun->load() > 0.5f)
            lfos[i].lfo.follow (lfoClocks[i].getPosition());
        else
            lfos[i].lfo.stopFollowing();
    }

    // Pitch envelope: exponential, down to 1 % of Amount after the Decay time (an analog kick drum's quick drop)
    block.pitchEnvSemitones = params.pitchEnvAmount->load();
    block.pitchEnvCoeff     = std::exp (std::log (0.01) / (juce::jmax (0.001, (double) params.pitchEnvDecay->load()) * sampleRate));

    const double pitchEnvAttack = params.pitchEnvAttack->load();
    block.pitchEnvRise   = pitchEnvAttack >= shortestTime ? 1.0 / (pitchEnvAttack * sampleRate) : 1.0;
    block.pitchEnvTarget = (int) params.pitchEnvTarget->load();
}

VoiceModulation::Sample VoiceModulation::getNextSample()
{
    Sample mod;

    // LFOs: each -depth..+depth, sent to one target. Two on the same target add up.
    double lfoSemitones = 0.0, lfoOsc2Semitones = 0.0, lfoFm = 0.0;

    for (size_t i = 0; i < lfos.size(); ++i)
    {
        const auto& settings = block.lfos[i];
        auto& voiceLfo = lfos[i];

        // Fade In (always exactly 1 when it's off)
        voiceLfo.fade = juce::jmin (1.0, voiceLfo.fade + settings.fadeStep);
        voiceLfo.fadeLevel += lfoFadeCoeff * (voiceLfo.fade - voiceLfo.fadeLevel);
        if (std::abs (voiceLfo.fade - voiceLfo.fadeLevel) < 1.0e-5)
            voiceLfo.fadeLevel = voiceLfo.fade;

        const double value  = voiceLfo.lfo.getNextSample (settings.increment);
        const double depth  = settings.depth * voiceLfo.fadeLevel;
        const double amount = value * depth;

        switch (settings.target)
        {
            case LfoTarget::cutoff:     mod.lfoOctaves   += amount * maxLfoOctaves;        break;
            case LfoTarget::pitch:      lfoSemitones     += amount * maxLfoSemitones;      break;
            case LfoTarget::volume:     mod.lfoGain      *= 1.0 - depth * 0.5 * (1.0 - value);   break;   // dips, never boosts
            case LfoTarget::pulseWidth: mod.lfoWidth     += amount * maxLfoWidth;          break;
            case LfoTarget::osc2Pitch:  lfoOsc2Semitones += amount * maxLfoSemitones;      break;
            case LfoTarget::fm:         lfoFm            += amount * maxLfoFm;             break;
            case LfoTarget::pan:        mod.lfoPan       += amount;                        break;
            default:                    jassertfalse;                                      break;
        }
    }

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

    // Pitch = note or glide + pitch bend + vibrato + LFOs + pitch envelope (each copy then adds its own offset)
    const double semitones = currentNote - 69.0 + block.bendSemitones + vibrato + lfoSemitones + pitchEnv;   // from A4
    mod.increment = 440.0 * std::exp2 (semitones / 12.0) / sampleRate;

    // Osc 2 alone: moves against Osc 1, or changes the tone when it is synced
    const double osc2Semitones = lfoOsc2Semitones
                               + (block.pitchEnvTarget == PitchEnvTarget::osc2 ? envelope : 0.0);
    if (! juce::exactlyEqual (osc2Semitones, 0.0))
        mod.osc2Shift = std::exp2 (osc2Semitones / 12.0);

    // FM amount, lightly smoothed (about 2 ms): a retriggered envelope jumps, and FM turns a jump into a click
    const double fmOffset = lfoFm
                          + (block.pitchEnvTarget == PitchEnvTarget::fm ? envelope / pitchEnvSemitonesForFullFm : 0.0);
    const float  fmTarget = juce::jlimit (0.0f, 1.0f, smoothedFm.getNextValue() + (float) fmOffset);
    fmLevel = fmLevel < 0.0f ? fmTarget : fmLevel + fmCoeff * (fmTarget - fmLevel);
    if (fmLevel < 1.0e-5f)
        fmLevel = 0.0f;
    mod.fm = fmLevel;

    mod.note = currentNote;
    return mod;
}
