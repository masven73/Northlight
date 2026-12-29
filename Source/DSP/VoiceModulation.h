#pragma once

#include "DSP/Lfo.h"
#include "DSP/LfoClock.h"
#include "DSP/VoiceParameters.h"

//==============================================================================
// Everything that moves a voice's sound while a note plays, except the envelopes: the two LFOs, glide, pitch wheel,
// vibrato (mod wheel) and pitch envelope. SynthVoice owns one, calls startBlock() at the start of each block, and
// getNextSample() for each sample, which says where the modulation puts the voice.
//
// A new modulation target gets a field in Sample and a case in getNextSample().
class VoiceModulation
{
public:
    using LfoClocks = std::array<LfoClock, numLfos>;

    // The mod wheel (0..1) and the LFO clocks are owned by NorthlightSynthesiser and shared by all voices
    VoiceModulation (const VoiceParameters& parameters, const float& modWheelSource, const LfoClocks& lfoClockSource);

    void prepare (double newSampleRate);

    // Where the modulation puts the voice for one sample
    struct Sample
    {
        double increment  = 0.0;   // Osc 1 phase step (before each copy's own pitch offset)
        double note       = 0.0;   // the note being played, with glide, for Key Track (60 = middle C)
        double lfoOctaves = 0.0;   // filter cutoff offset from the LFOs
        double lfoWidth   = 0.0;   // pulse width offset from the LFOs
        double lfoGain    = 1.0;   // level from the LFOs (tremolo)
        double lfoPan     = 0.0;   // position from the LFOs: -1 left, 0 centre, +1 right
        double osc2Shift  = 1.0;   // Osc 2's extra frequency ratio, from the LFOs and pitch envelope
        float  fm         = 0.0f;  // FM amount: the knob, moved by the LFOs and pitch envelope (0..1)
    };

    void startBlock();
    Sample getNextSample();   // advances the LFOs, glide, vibrato and pitch envelope

    //==============================================================================
    // Moves to a new note: slides there from the previous one (allowGlide, and Glide above 0), or jumps
    void startGlide (int midiNote, bool allowGlide);

    // A fresh sound: nothing carries on from what the voice played before. Before restart().
    void startSound();

    // Starts the LFOs and the pitch envelope again. continuing: from a sound that goes on (Mono, Legato), without clicks.
    void restart (bool continuing);

    // MIDI pitch wheel: 0..16383, centre 8192
    void setPitchWheel (int newPitchWheelValue) noexcept
    {
        pitchWheel = juce::jlimit (-1.0f, 1.0f, (float) (newPitchWheelValue - 8192) / 8191.0f);
    }

private:
    void updateParameters();

    // How far each LFO target moves with Depth at 100 %
    static constexpr double maxLfoOctaves   = 4.0;    // cutoff
    static constexpr double maxLfoSemitones = 12.0;   // pitch
    static constexpr double maxLfoWidth     = 0.45;   // pulse width (0..1 of a cycle)
    static constexpr double maxLfoFm        = 0.5;    // FM knob (0..1)

    // Pitch envelope on FM: this many semitones of Amount move the FM knob all the way
    static constexpr double pitchEnvSemitonesForFullFm = 48.0;

    // Vibrato depth with the mod wheel fully up: +/- half a semitone (50 cents)
    static constexpr float maxVibratoSemitones = 0.5f;

    // Times shorter than this count as Off (Pitch Env Attack, Fade In)
    static constexpr double shortestTime = 0.0005;

    const VoiceParameters& params;
    const float& modWheel;
    const LfoClocks& lfoClocks;
    double sampleRate = 44100.0;

    // Settings that stay the same for a whole block, read from the parameters at its start
    struct BlockLfo
    {
        double increment = 0.0;   // phase step per sample
        double depth     = 0.0;
        double fadeStep  = 1.0;   // Fade In: how much of Depth is added per sample
        int    target    = LfoTarget::cutoff;
    };

    struct Block
    {
        std::array<BlockLfo, numLfos> lfos;
        double bendSemitones     = 0.0;   // pitch wheel times Bend Range
        double vibratoIncrement  = 0.0;   // vibrato phase step per sample
        double pitchEnvSemitones = 0.0;   // Pitch Env Amount
        double pitchEnvCoeff     = 0.0;   // pitch envelope fall per sample
        double pitchEnvRise      = 1.0;   // pitch envelope rise per sample, during its Attack
        int    pitchEnvTarget    = PitchEnvTarget::bothOscs;
    };

    Block block;

    struct VoiceLfo
    {
        Lfo    lfo;
        double fade      = 1.0;   // Fade In: 0..1, how much of Depth this note has reached
        double fadeLevel = 1.0;   // the same, smoothed: a Mono note that starts the fade again doesn't click
    };

    std::array<VoiceLfo, numLfos> lfos {{ { Lfo { 0 } }, { Lfo { 1 } } }};
    double lfoFadeCoeff = 1.0;

    juce::SmoothedValue<float> vibratoDepth;
    double vibratoPhase = 0.0;
    float  pitchWheel   = 0.0f;   // -1..+1

    // Pitch as a MIDI note number with fractions, so a glide is a straight line in semitones.
    // Kept after the note ends: the voice's next note glides from here.
    double currentNote      = -1.0;   // -1: never played yet (nothing to glide from)
    double targetNote       = 69.0;
    double glideStep        = 0.0;    // semitones per sample
    int    glideSamplesLeft = 0;

    // Pitch envelope: rises to 1 during its Attack (or starts there), then falls towards 0. Times Amount.
    double pitchEnvLevel  = 0.0;
    bool   pitchEnvRising = false;

    juce::SmoothedValue<float> smoothedFm;   // the FM knob, 0..1
    float  fmLevel = -1.0f;                  // the FM amount after modulation, smoothed; -1: jump to the next one
    float  fmCoeff = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceModulation)
};
