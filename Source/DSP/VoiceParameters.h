#pragma once

#include "Parameters.h"

//==============================================================================
// One LFO's parameters, except its speed (see LfoClock)
struct LfoParameters
{
    std::atomic<float>* shape;
    std::atomic<float>* target;
    std::atomic<float>* depth;
    std::atomic<float>* freeRun;
    std::atomic<float>* fadeIn;
};

inline constexpr int numLfos = 2;

//==============================================================================
// The parameters every voice reads, fetched once from the processor's AudioProcessorValueTreeState and shared by
// all voices (the processor owns it). Each is the parameter's raw value: read it with load() on the audio thread.
struct VoiceParameters
{
    explicit VoiceParameters (juce::AudioProcessorValueTreeState& state)
        : wave            (getRawParameter (state, ParamID::wave)),
          pulseWidth      (getRawParameter (state, ParamID::pulseWidth)),
          osc2Wave        (getRawParameter (state, ParamID::osc2Wave)),
          osc2PulseWidth  (getRawParameter (state, ParamID::osc2PulseWidth)),
          osc2Octave      (getRawParameter (state, ParamID::osc2Octave)),
          osc2Semi        (getRawParameter (state, ParamID::osc2Semi)),
          osc2Detune      (getRawParameter (state, ParamID::osc2Detune)),
          osc2Mix         (getRawParameter (state, ParamID::osc2Mix)),
          attack          (getRawParameter (state, ParamID::attack)),
          decay           (getRawParameter (state, ParamID::decay)),
          sustain         (getRawParameter (state, ParamID::sustain)),
          release         (getRawParameter (state, ParamID::release)),
          cutoff          (getRawParameter (state, ParamID::cutoff)),
          resonance       (getRawParameter (state, ParamID::resonance)),
          filterEnvAmount (getRawParameter (state, ParamID::filterEnvAmount)),
          filterType      (getRawParameter (state, ParamID::filterType)),
          filterSlope     (getRawParameter (state, ParamID::filterSlope)),
          filterDrive     (getRawParameter (state, ParamID::filterDrive)),
          filterVelocity  (getRawParameter (state, ParamID::filterVelocity)),
          ampVelocity     (getRawParameter (state, ParamID::ampVelocity)),
          filterAttack    (getRawParameter (state, ParamID::filterAttack)),
          filterDecay     (getRawParameter (state, ParamID::filterDecay)),
          filterSustain   (getRawParameter (state, ParamID::filterSustain)),
          filterRelease   (getRawParameter (state, ParamID::filterRelease)),
          lfos            {{ { getRawParameter (state, ParamID::lfoShape),
                               getRawParameter (state, ParamID::lfoTarget),
                               getRawParameter (state, ParamID::lfoDepth),
                               getRawParameter (state, ParamID::lfoFree),
                               getRawParameter (state, ParamID::lfoFadeIn) },
                             { getRawParameter (state, ParamID::lfo2Shape),
                               getRawParameter (state, ParamID::lfo2Target),
                               getRawParameter (state, ParamID::lfo2Depth),
                               getRawParameter (state, ParamID::lfo2Free),
                               getRawParameter (state, ParamID::lfo2FadeIn) } }},
          bendRange       (getRawParameter (state, ParamID::bendRange)),
          vibRate         (getRawParameter (state, ParamID::vibRate)),
          glideTime       (getRawParameter (state, ParamID::glide)),
          pitchEnvAmount  (getRawParameter (state, ParamID::pitchEnvAmount)),
          pitchEnvDecay   (getRawParameter (state, ParamID::pitchEnvDecay)),
          ampEnvCurve     (getRawParameter (state, ParamID::ampEnvCurve)),
          filterEnvCurve  (getRawParameter (state, ParamID::filterEnvCurve)),
          filterKeyTrack  (getRawParameter (state, ParamID::filterKeyTrack)),
          unisonVoices    (getRawParameter (state, ParamID::unisonVoices)),
          unisonDetune    (getRawParameter (state, ParamID::unisonDetune)),
          unisonWidth     (getRawParameter (state, ParamID::unisonWidth)),
          voiceSpread     (getRawParameter (state, ParamID::voiceSpread)),
          unisonPhase     (getRawParameter (state, ParamID::unisonPhase)),
          subWave         (getRawParameter (state, ParamID::subWave)),
          subOctave       (getRawParameter (state, ParamID::subOctave)),
          subMix          (getRawParameter (state, ParamID::subMix)),
          osc2Sync        (getRawParameter (state, ParamID::osc2Sync)),
          osc2Ring        (getRawParameter (state, ParamID::osc2Ring)),
          osc2Fm          (getRawParameter (state, ParamID::osc2Fm)),
          pitchEnvTarget  (getRawParameter (state, ParamID::pitchEnvTarget)),
          pitchEnvAttack  (getRawParameter (state, ParamID::pitchEnvAttack)),
          voiceDrift      (getRawParameter (state, ParamID::voiceDrift)),
          noiseMix        (getRawParameter (state, ParamID::noiseMix))
    {
    }

    std::atomic<float>* const wave;
    std::atomic<float>* const pulseWidth;
    std::atomic<float>* const osc2Wave;
    std::atomic<float>* const osc2PulseWidth;
    std::atomic<float>* const osc2Octave;
    std::atomic<float>* const osc2Semi;
    std::atomic<float>* const osc2Detune;
    std::atomic<float>* const osc2Mix;
    std::atomic<float>* const attack;
    std::atomic<float>* const decay;
    std::atomic<float>* const sustain;
    std::atomic<float>* const release;
    std::atomic<float>* const cutoff;
    std::atomic<float>* const resonance;
    std::atomic<float>* const filterEnvAmount;
    std::atomic<float>* const filterType;
    std::atomic<float>* const filterSlope;
    std::atomic<float>* const filterDrive;
    std::atomic<float>* const filterVelocity;
    std::atomic<float>* const ampVelocity;
    std::atomic<float>* const filterAttack;
    std::atomic<float>* const filterDecay;
    std::atomic<float>* const filterSustain;
    std::atomic<float>* const filterRelease;
    const std::array<LfoParameters, numLfos> lfos;
    std::atomic<float>* const bendRange;
    std::atomic<float>* const vibRate;
    std::atomic<float>* const glideTime;
    std::atomic<float>* const pitchEnvAmount;
    std::atomic<float>* const pitchEnvDecay;
    std::atomic<float>* const ampEnvCurve;
    std::atomic<float>* const filterEnvCurve;
    std::atomic<float>* const filterKeyTrack;
    std::atomic<float>* const unisonVoices;
    std::atomic<float>* const unisonDetune;
    std::atomic<float>* const unisonWidth;
    std::atomic<float>* const voiceSpread;
    std::atomic<float>* const unisonPhase;
    std::atomic<float>* const subWave;
    std::atomic<float>* const subOctave;
    std::atomic<float>* const subMix;
    std::atomic<float>* const osc2Sync;
    std::atomic<float>* const osc2Ring;
    std::atomic<float>* const osc2Fm;
    std::atomic<float>* const pitchEnvTarget;
    std::atomic<float>* const pitchEnvAttack;
    std::atomic<float>* const voiceDrift;
    std::atomic<float>* const noiseMix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceParameters)
};
