#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Oscillator.h"
#include "DSP/Lfo.h"
#include "DSP/Envelope.h"
#include "DSP/Svf.h"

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
// Signal path per sample, for each unison copy: Osc 1 + Osc 2 (crossfaded by Mix) -> velocity -> drive
// -> filter (12 or 24 dB) -> panned into left and right. Then the copies' sum -> amp envelope.
// The sub-oscillator is not copied by Unison: one per voice, in the centre, with its own drive and filter
// (set like copy 0's), added to the copies' sum, so the low end stays solid with any Unison setting.
// With Unison Voices at 1 there is one copy in the centre: the voice is mono, as before 1.3.0.
// The LFO, filter envelope, key tracking, velocity, pitch wheel, vibrato, glide and pitch envelope modulate along the way.
//
// Voice Spread gives every voice (and every copy) small fixed offsets in pitch, cutoff and envelope times, drawn
// once from the voice's index: like the slightly different voices of an analog synth, and the same on every run.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    SynthVoice (juce::AudioProcessorValueTreeState& state, const float& modWheelSource, const double& tempoSource,
                int voiceIndex);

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
    void addToOutput (juce::AudioBuffer<float>& output, int startSample, int numSamples);
    void startGlide (int midiNote, bool allowGlide);
    float getCutoffTarget() const;
    float getLevel (float velocity) const;
    void setUpUnison();
    void updateCopyOffsets (float detuneSemitones, float spread);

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

    // Voice Spread at 100 %: the largest offsets a voice or copy can get
    static constexpr float maxSpreadSemitones = 0.15f;   // pitch, +/- 15 cents
    static constexpr float maxSpreadOctaves   = 0.5f;    // cutoff, +/- half an octave
    static constexpr float maxSpreadEnvTime   = 0.25f;   // envelope times, +/- 25 %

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
    std::atomic<float>* unisonVoices    = nullptr;
    std::atomic<float>* unisonDetune    = nullptr;
    std::atomic<float>* unisonWidth     = nullptr;
    std::atomic<float>* voiceSpread     = nullptr;
    std::atomic<float>* unisonPhase     = nullptr;
    std::atomic<float>* subWave         = nullptr;
    std::atomic<float>* subOctave       = nullptr;
    std::atomic<float>* subMix          = nullptr;

    const float& modWheel;   // owned by NorthlightSynthesiser
    const double& tempo;     // BPM, owned by NorthlightSynthesiser

    // Unison copies: each has its own oscillators and filter. Copy 0 alone is the classic voice.
    struct Copy
    {
        Oscillator osc1, osc2;
        Svf stage1, stage2;           // the filter: stage 2 only adds to it at 24 dB
        float detuneSlot  = 0.0f;     // -1..+1: where this copy sits in the Detune spread
        float panSlot     = 0.0f;     // -1..+1: where it sits in the stereo spread (times Width)
        float spreadPitch = 0.0f;     // -1..+1, fixed: its Voice Spread offsets
        float spreadCutoff = 0.0f;
        double pitchRatio = 1.0;      // frequency ratio from Detune and Spread (updated every block)
        float  cutoffRatio = 1.0f;    // cutoff ratio from Spread
        SvfCoefficients coeffs1, coeffs2;
    };

    std::array<Copy, maxUnison> copies;
    int   numCopies  = 1;              // copies playing the current note (Unison Voices, set when a note starts)
    float copyGain   = 1.0f;           // 1/sqrt (copies): about the same loudness with any number of copies
    float spreadEnv  = 0.0f;           // -1..+1, fixed: this voice's Voice Spread envelope-time offset
    juce::Random random;               // start phases of unison copies (seeded from the voice index: reproducible)
    juce::SmoothedValue<float> smoothedWidth;
    juce::SmoothedValue<float> smoothedDetune;   // semitones from the centre to the outermost copy
    juce::SmoothedValue<float> smoothedSpread;   // 0..1

    // Oscillators (shared settings; each copy has its own oscillators)
    int    waveform1 = Waveform::saw, waveform2 = Waveform::saw;
    double width1    = 0.5,           width2    = 0.5;   // pulse widths, 0..1 of a cycle
    double osc2Ratio = 1.0;                              // Osc 2 frequency relative to Osc 1
    juce::SmoothedValue<float> smoothedMix;

    // Sub-oscillator: one per voice (not unisoned), follows Osc 1's pitch (and copy 0's Voice Spread offset)
    Oscillator subOsc;
    Svf subStage1, subStage2;
    int    subShape      = Waveform::square;
    double subRatio      = 0.5;   // frequency relative to Osc 1: 1/2 or 1/4
    double subPitchRatio = 1.0;   // Voice Spread pitch offset (copy 0's)
    juce::SmoothedValue<float> smoothedSub;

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
    std::array<float, 2> lastOutput    {};   // the last sample this voice produced, left and right
    std::array<float, 2> declickOffset {};   // what is still fading out, added to the output
    float declickCoeff  = 0.0f;
    juce::AudioBuffer<float> voiceBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthVoice)
};
