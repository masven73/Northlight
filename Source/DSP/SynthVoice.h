#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/Oscillator.h"
#include "DSP/Lfo.h"
#include "DSP/Envelope.h"

//==============================================================================
// A "sound" that every voice can play. Applies to all notes and MIDI channels.
struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

//==============================================================================
// One voice = one playing note. NorthlightSynthesiser distributes notes across the voices.
//
// Signal path per sample: Osc 1 + Osc 2 (crossfaded by Mix) -> velocity -> drive -> filter (12 or 24 dB) -> amp envelope.
// The LFO, filter envelope, key tracking, velocity, pitch wheel, vibrato, glide and pitch envelope modulate along the way.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    SynthVoice (juce::AudioProcessorValueTreeState& state, const float& modWheelSource, const double& tempoSource);

    void prepare (double sampleRate, int maxBlockSize);

    // How the next startNote() begins. The default is a fresh note (Poly). In Mono and Legato,
    // NorthlightSynthesiser sets this just before it moves the one voice to a new note.
    struct NoteStart
    {
        bool continueSound = false;   // the voice is sounding: keep its oscillators, filter and envelope levels
        bool retrigger     = true;    // restart the envelopes (from their current level when continuing)
        bool glide         = true;    // slide from this voice's previous note (when Glide is above 0)
    };

    void setNextNoteStart (NoteStart start) noexcept { nextStart = start; }

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<SynthSound*> (s) != nullptr; }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;

    // MIDI pitch wheel: 0..16383, centre 8192. Stored as -1..+1, scaled by the bend range when rendering.
    void pitchWheelMoved (int newPitchWheelValue) override
    {
        pitchWheel = juce::jlimit (-1.0f, 1.0f, (float) (newPitchWheelValue - 8192) / 8191.0f);
    }

    // The mod wheel is read from NorthlightSynthesiser instead (see above)
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override;
    using juce::SynthesiserVoice::renderNextBlock;   // keeps the double-precision version visible (never used)

private:
    void updateParameters();
    void renderDeclickOnly (juce::AudioBuffer<float>& output, int startSample, int numSamples);
    void startGlide (int midiNote, bool allowGlide);
    float getCutoffTarget() const;
    float getLevel (float velocity) const;

    // Drive: soft saturation, tanh (g x) / tanh (g). As g goes to 0 this becomes x itself, so the knob fades in
    // from a clean signal; a full-level peak (x = 1) stays at 1 whatever the drive, so it thickens rather than boosts.
    static float saturate (float x, float drive)
    {
        const float g = drive * maxDriveGain;
        return g < 1.0e-3f ? x : std::tanh (g * x) / std::tanh (g);
    }

    static constexpr float maxDriveGain        = 8.0f;   // Drive at 100 %: about +18 dB into the tanh curve
    static constexpr float maxVelocityOctaves  = 4.0f;   // Velocity at 100 %: the softest notes play 4 octaves darker
    static constexpr double keyTrackCentre     = 60.0;   // Key Track: middle C (C4) plays at the Cutoff knob's value

    // 24 dB slope: the second stage has a flat response (Q 0.707), so Resonance stays the first stage's.
    // Its band-pass is scaled to 0 dB at the cutoff, so Band-pass keeps its level at either slope.
    static constexpr float secondStageQ        = juce::MathConstants<float>::sqrt2 * 0.5f;
    static constexpr float secondStageBandGain = juce::MathConstants<float>::sqrt2;

    // Pulse width after LFO modulation, kept inside the knob's range
    static double clampWidth (double w) { return juce::jlimit (0.05, 0.95, w); }

    // How far each LFO target moves with Depth at 100 %
    static constexpr double maxLfoOctaves   = 4.0;    // cutoff
    static constexpr double maxLfoSemitones = 12.0;   // pitch
    static constexpr double maxLfoWidth     = 0.45;   // pulse width (0..1 of a cycle)

    // Vibrato depth with the mod wheel fully up: +/- half a semitone (50 cents)
    static constexpr float maxVibratoSemitones = 0.5f;

    // Parameters (owned by the processor's AudioProcessorValueTreeState)
    std::atomic<float>* wave            = nullptr;
    std::atomic<float>* pulseWidth      = nullptr;
    std::atomic<float>* osc2Wave        = nullptr;
    std::atomic<float>* osc2PulseWidth  = nullptr;
    std::atomic<float>* osc2Octave      = nullptr;
    std::atomic<float>* osc2Semi        = nullptr;
    std::atomic<float>* osc2Detune      = nullptr;
    std::atomic<float>* osc2Mix         = nullptr;
    std::atomic<float>* attack          = nullptr;
    std::atomic<float>* decay           = nullptr;
    std::atomic<float>* sustain         = nullptr;
    std::atomic<float>* release         = nullptr;
    std::atomic<float>* cutoff          = nullptr;
    std::atomic<float>* resonance       = nullptr;
    std::atomic<float>* filterEnvAmount = nullptr;
    std::atomic<float>* filterType      = nullptr;
    std::atomic<float>* filterSlope     = nullptr;
    std::atomic<float>* filterDrive     = nullptr;
    std::atomic<float>* filterVelocity  = nullptr;
    std::atomic<float>* ampVelocity     = nullptr;
    std::atomic<float>* filterAttack    = nullptr;
    std::atomic<float>* filterDecay     = nullptr;
    std::atomic<float>* filterSustain   = nullptr;
    std::atomic<float>* filterRelease   = nullptr;
    std::atomic<float>* lfoShape        = nullptr;
    std::atomic<float>* lfoTarget       = nullptr;
    std::atomic<float>* lfoRate         = nullptr;
    std::atomic<float>* lfoDepth        = nullptr;
    std::atomic<float>* lfoSync         = nullptr;
    std::atomic<float>* bendRange       = nullptr;
    std::atomic<float>* vibRate         = nullptr;
    std::atomic<float>* glideTime       = nullptr;
    std::atomic<float>* pitchEnvAmount  = nullptr;
    std::atomic<float>* pitchEnvDecay   = nullptr;
    std::atomic<float>* ampEnvCurve     = nullptr;
    std::atomic<float>* filterEnvCurve  = nullptr;
    std::atomic<float>* filterKeyTrack  = nullptr;

    const float& modWheel;   // owned by NorthlightSynthesiser
    const double& tempo;     // BPM, owned by NorthlightSynthesiser

    // Oscillators
    Oscillator osc1, osc2;
    int    waveform1 = Waveform::saw, waveform2 = Waveform::saw;
    double width1    = 0.5,           width2    = 0.5;   // pulse widths, 0..1 of a cycle
    double osc2Ratio = 1.0;                              // Osc 2 frequency relative to Osc 1
    juce::SmoothedValue<float> smoothedMix;

    // Filter and envelopes
    Envelope ampEnv;          // amplitude
    Envelope filterEnv;       // filter cutoff
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedCutoff { 5000.0f };
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::StateVariableTPTFilter<float> filter2;   // the second stage of the 24 dB slope (flat: no resonance peak)
    juce::SmoothedValue<float> smoothedSlope;            // 0 = 12 dB, 1 = 24 dB: switching crossfades the stages
    int   activeFilterType = -1;      // FilterType the filter is set to (-1: not yet)
    float noteVelocity     = 1.0f;    // 0..1, for Velocity -> cutoff (a legato note keeps its phrase's velocity)
    juce::SmoothedValue<float> smoothedDrive;
    juce::SmoothedValue<float> smoothedKeyTrack;         // 0..1: how much the cutoff follows the note

    // Modulation
    Lfo lfo;
    juce::SmoothedValue<float> vibratoDepth;
    double vibratoPhase = 0.0;
    float  pitchWheel   = 0.0f;   // -1..+1

    // Pitch as a MIDI note number with fractions, so a glide is a straight line in semitones.
    // Kept after the note ends: the voice's next note glides from here.
    double currentNote      = -1.0;   // -1: never played yet (nothing to glide from)
    double targetNote       = 69.0;
    double glideStep        = 0.0;    // semitones per sample
    int    glideSamplesLeft = 0;

    // Pitch envelope: 1 when a note starts, falling towards 0 (times Amount = semitones away from the note)
    double pitchEnvLevel = 0.0;

    NoteStart nextStart;
    juce::SmoothedValue<float> smoothedLevel;   // note velocity; smoothed for Mono notes that change it mid-sound
    bool   noteReleased  = false;   // key let go, envelopes in their release

    // De-click: when a sounding note is cut off without its release (its voice is taken for a new note, or a hard
    // stop), the level it had fades out over a few milliseconds instead of jumping to 0, which would crackle
    float lastOutput    = 0.0f;   // the last sample this voice produced
    float declickOffset = 0.0f;   // what is still fading out, added to the output
    float declickCoeff  = 0.0f;
    juce::AudioBuffer<float> voiceBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthVoice)
};
