#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Drift.h"
#include "DSP/Oscillator.h"
#include "DSP/Envelope.h"
#include "DSP/VoiceFilter.h"
#include "DSP/VoiceModulation.h"
#include "DSP/VoiceParameters.h"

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
// Signal path per sample, for each unison copy: Osc 1 + Osc 2 (crossfaded by Mix; Osc 2 can sync to Osc 1, ring
// modulate it and frequency modulate it) -> velocity -> drive
// -> filter (12 or 24 dB) -> panned into left and right. Then the copies' sum -> amp envelope.
// The sub-oscillator is not copied by Unison: one per voice, in the centre, with its own drive and filter
// (set like copy 0's), added to the copies' sum, so the low end stays solid with any Unison setting. The Noise knob's
// noise goes the same way, through the same filter.
// With Unison Voices at 1 there is one copy in the centre: the voice is mono, as before 1.3.0.
// The filter envelope, key tracking and velocity modulate along the way, and so does VoiceModulation: the two LFOs, pitch
// wheel, vibrato, glide and pitch envelope.
//
// Voice Spread gives every voice (and every copy) small fixed offsets in pitch, cutoff and envelope times, drawn
// once from the voice's index: like the slightly different voices of an analog synth, and the same on every run.
// Voice Drift lets the pitch of every oscillator (two per copy) wander slowly by itself, on through notes and pauses.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    SynthVoice (const VoiceParameters& parameters, const float& modWheelSource,
                const VoiceModulation::LfoClocks& lfoClockSource, int voiceIndex);

    static constexpr int maxUnison = 8;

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

    void pitchWheelMoved (int newPitchWheelValue) override { modulation.setPitchWheel (newPitchWheelValue); }

    // The mod wheel is read from NorthlightSynthesiser instead (see VoiceModulation)
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override;
    using juce::SynthesiserVoice::renderNextBlock;   // keeps the double-precision version visible (never used)

private:
    void updateParameters();
    void renderDeclickOnly (juce::AudioBuffer<float>& output, int startSample, int numSamples);
    void addToOutput (juce::AudioBuffer<float>& output, int startSample, int numSamples);
    float getCutoffTarget() const;
    float getNextCutoff (const VoiceModulation::Sample&, float envOctaves);
    float getLevel (float velocity) const;
    void setUpUnison();
    void updateCopyOffsets (float detuneSemitones, float spread, float drift);
    void advanceDrift (int numSamples);

    struct Copy;
    float getOscillators (Copy&, double increment1, double increment2, double lfoWidth, float mix, float ring, float fm);

    static constexpr float maxVelocityOctaves  = 4.0f;   // Velocity at 100 %: the softest notes play 4 octaves darker
    static constexpr double keyTrackCentre     = 60.0;   // Key Track: middle C (C4) plays at the Cutoff knob's value

    // Pulse width after LFO modulation, kept inside the knob's range
    static double clampWidth (double w) { return juce::jlimit (0.05, 0.95, w); }

    // FM at 100 %: how far a sine on Osc 2 pushes Osc 1's phase, in cycles (one cycle = a modulation index of 6.3)
    static constexpr double maxFmCycles = 1.0;
    static constexpr double maxNoiseFm  = 0.25;   // the same for Noise, which is much rougher

    // Voice Spread at 100 %: the largest offsets a voice or copy can get
    static constexpr float maxSpreadSemitones = 0.15f;   // pitch, +/- 15 cents
    static constexpr float maxSpreadOctaves   = 0.5f;    // cutoff, +/- half an octave
    static constexpr float maxSpreadEnvTime   = 0.25f;   // envelope times, +/- 25 %

    // Voice Drift at 100 %: the furthest an oscillator wanders
    static constexpr float maxDriftSemitones = 0.1f;     // +/- 10 cents

    const VoiceParameters& params;   // shared by all voices, owned by the processor
    VoiceModulation modulation;      // LFOs, glide, pitch wheel, vibrato and pitch envelope

    // Unison copies: each has its own oscillators and filter. Copy 0 alone is the classic voice.
    struct Copy
    {
        Oscillator osc1, osc2;
        VoiceFilter filter;
        float detuneSlot  = 0.0f;     // -1..+1: where this copy sits in the Detune spread
        float panSlot     = 0.0f;     // -1..+1: where it sits in the stereo spread (times Width)
        float spreadPitch = 0.0f;     // -1..+1, fixed: its Voice Spread offsets
        float spreadCutoff = 0.0f;
        Drift  drift1, drift2;        // Osc 1's and Osc 2's own slow wander
        double pitchRatio1 = 1.0;     // frequency ratios from Detune, Spread and Drift (updated every block)
        double pitchRatio2 = 1.0;
        float  cutoffRatio = 1.0f;    // cutoff ratio from Spread
        float  dcLevel = 0.0f;        // the constant part of the oscillators' sum, taken out (see getOscillators)
        VoiceFilter::Coefficients coeffs;   // used when Voice Spread moves this copy's cutoff
    };

    std::array<Copy, maxUnison> copies;
    int   numCopies  = 1;              // copies playing the current note (Unison Voices, set when a note starts)
    float copyGain   = 1.0f;           // 1/sqrt (copies): about the same loudness with any number of copies
    float spreadEnv  = 0.0f;           // -1..+1, fixed: this voice's Voice Spread envelope-time offset
    const juce::int64 driftSeed;       // from the voice index: every voice drifts its own way
    juce::Random random;               // start phases of unison copies (seeded from the voice index: reproducible)
    juce::SmoothedValue<float> smoothedWidth;
    juce::SmoothedValue<float> smoothedDetune;   // semitones from the centre to the outermost copy
    juce::SmoothedValue<float> smoothedSpread;   // 0..1
    juce::SmoothedValue<float> smoothedDrift;    // 0..1

    // Oscillators (shared settings; each copy has its own oscillators)
    int    waveform1 = Waveform::saw, waveform2 = Waveform::saw;
    double width1    = 0.5,           width2    = 0.5;   // pulse widths, 0..1 of a cycle
    double osc2Ratio = 1.0;                              // Osc 2 frequency relative to Osc 1
    juce::SmoothedValue<float> smoothedMix;
    bool   osc2Synced = false;                           // Osc 2 starts over with every cycle of Osc 1
    juce::SmoothedValue<float> smoothedRing;             // 0..1: Osc 2 fades into Osc 1 x Osc 2
    float  dcCoeff = 0.0f;                               // how fast dcLevel follows
    float  driveDcCoeff = 0.0f;                          // the same for the shift Drive causes (see VoiceFilter)

    // Sub-oscillator: one per voice (not unisoned), follows Osc 1's pitch (and copy 0's Voice Spread and Drift)
    Oscillator subOsc;
    VoiceFilter subFilter;
    int    subShape      = Waveform::square;
    double subRatio      = 0.5;   // frequency relative to Osc 1: 1/2 or 1/4
    double subPitchRatio = 1.0;   // Voice Spread and Drift (copy 0's Osc 1)
    juce::SmoothedValue<float> smoothedSub;
    juce::Random noise;                      // the Noise knob: one per voice, through the sub's drive and filter
    juce::SmoothedValue<float> smoothedNoise;

    // Filter and envelopes
    Envelope ampEnv;          // amplitude
    Envelope filterEnv;       // filter cutoff
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedCutoff { 5000.0f };
    juce::SmoothedValue<float> smoothedSlope;            // 0 = 12 dB, 1 = 24 dB: switching crossfades the stages
    Svf::Type svfType = Svf::Type::lowPass;
    bool  bandPass    = false;
    float filterResonance = 0.707f;
    float noteVelocity     = 1.0f;    // 0..1, for Velocity -> cutoff (a legato note keeps its phrase's velocity)
    juce::SmoothedValue<float> smoothedDrive;
    juce::SmoothedValue<float> smoothedKeyTrack;         // 0..1: how much the cutoff follows the note

    NoteStart nextStart;
    juce::SmoothedValue<float> smoothedLevel;   // note velocity; smoothed for Mono notes that change it mid-sound
    bool   noteReleased  = false;   // key let go, envelopes in their release

    // De-click: when a sounding note is cut off without its release (its voice is taken for a new note, or a hard
    // stop), the level it had fades out over a few milliseconds instead of jumping to 0, which would crackle
    std::array<float, 2> lastOutput    {};   // the last sample this voice produced, left and right
    std::array<float, 2> declickOffset {};   // what is still fading out, added to the output
    float declickCoeff  = 0.0f;
    juce::AudioBuffer<float> voiceBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthVoice)
};
