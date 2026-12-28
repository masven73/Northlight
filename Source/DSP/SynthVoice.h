#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Oscillator.h"
#include "DSP/Lfo.h"
#include "DSP/LfoClock.h"
#include "DSP/Envelope.h"
#include "DSP/VoiceFilter.h"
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
// (set like copy 0's), added to the copies' sum, so the low end stays solid with any Unison setting.
// With Unison Voices at 1 there is one copy in the centre: the voice is mono, as before 1.3.0.
// The two LFOs, filter envelope, key tracking, velocity, pitch wheel, vibrato, glide and pitch envelope modulate along the way.
//
// Voice Spread gives every voice (and every copy) small fixed offsets in pitch, cutoff and envelope times, drawn
// once from the voice's index: like the slightly different voices of an analog synth, and the same on every run.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    using LfoClocks = std::array<LfoClock, numLfos>;

    SynthVoice (const VoiceParameters& parameters, const float& modWheelSource, const LfoClocks& lfoClockSource, int voiceIndex);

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

    struct BlockLfo
    {
        double increment = 0.0;   // phase step per sample
        double depth     = 0.0;
        double fadeStep  = 1.0;   // Fade In: how much of Depth is added per sample
        int    target    = LfoTarget::cutoff;
    };

    // Modulation settings that stay the same for a whole block (read from the parameters at its start)
    struct BlockModulation
    {
        double sampleRate        = 44100.0;
        double bendSemitones     = 0.0;   // pitch wheel times Bend Range
        double vibratoIncrement  = 0.0;   // vibrato phase step per sample
        float  envOctaves        = 0.0f;  // Filter Env Amount
        std::array<BlockLfo, numLfos> lfos;
        double pitchEnvSemitones = 0.0;   // Pitch Env Amount
        double pitchEnvCoeff     = 0.0;   // pitch envelope fall per sample
        double pitchEnvRise      = 1.0;   // pitch envelope rise per sample, during its Attack
        int    pitchEnvTarget    = PitchEnvTarget::bothOscs;
    };

    // Where the modulation puts the voice for one sample
    struct SampleModulation
    {
        double increment = 0.0;   // Osc 1 phase step (before each copy's own pitch offset)
        float  cutoffHz  = 0.0f;  // filter cutoff (before each copy's Voice Spread offset)
        double lfoWidth  = 0.0;   // pulse width offset from the LFOs
        double lfoGain   = 1.0;   // level from the LFOs (tremolo)
        double lfoPan    = 0.0;   // position from the LFOs: -1 left, 0 centre, +1 right
        double osc2Shift = 1.0;   // Osc 2's extra frequency ratio, from the LFOs and pitch envelope
        float  fm        = 0.0f;  // FM amount: the knob, moved by the LFOs and pitch envelope (0..1)
    };

    struct Copy;
    float getOscillators (Copy&, double increment1, double increment2, double lfoWidth, float mix, float ring, float fm);

    BlockModulation getBlockModulation();
    SampleModulation getNextModulation (const BlockModulation&);   // advances the LFOs, glide, envelopes and vibrato

    static constexpr float maxVelocityOctaves  = 4.0f;   // Velocity at 100 %: the softest notes play 4 octaves darker
    static constexpr double keyTrackCentre     = 60.0;   // Key Track: middle C (C4) plays at the Cutoff knob's value

    // Pulse width after LFO modulation, kept inside the knob's range
    static double clampWidth (double w) { return juce::jlimit (0.05, 0.95, w); }

    // How far each LFO target moves with Depth at 100 %
    static constexpr double maxLfoOctaves   = 4.0;    // cutoff
    static constexpr double maxLfoSemitones = 12.0;   // pitch
    static constexpr double maxLfoWidth     = 0.45;   // pulse width (0..1 of a cycle)
    static constexpr double maxLfoFm        = 0.5;    // FM knob (0..1)

    // Pitch envelope on FM: this many semitones of Amount move the FM knob all the way
    static constexpr double pitchEnvSemitonesForFullFm = 48.0;

    // FM at 100 %: how far a sine on Osc 2 pushes Osc 1's phase, in cycles (one cycle = a modulation index of 6.3)
    static constexpr double maxFmCycles = 1.0;
    static constexpr double maxNoiseFm  = 0.25;   // the same for Noise, which is much rougher

    // Vibrato depth with the mod wheel fully up: +/- half a semitone (50 cents)
    static constexpr float maxVibratoSemitones = 0.5f;

    // Voice Spread at 100 %: the largest offsets a voice or copy can get
    static constexpr float maxSpreadSemitones = 0.15f;   // pitch, +/- 15 cents
    static constexpr float maxSpreadOctaves   = 0.5f;    // cutoff, +/- half an octave
    static constexpr float maxSpreadEnvTime   = 0.25f;   // envelope times, +/- 25 %

    const VoiceParameters& params;   // shared by all voices, owned by the processor
    const float& modWheel;   // owned by NorthlightSynthesiser
    const LfoClocks& lfoClocks;   // the LFOs' speeds and free-running positions, owned by NorthlightSynthesiser

    // Unison copies: each has its own oscillators and filter. Copy 0 alone is the classic voice.
    struct Copy
    {
        Oscillator osc1, osc2;
        VoiceFilter filter;
        float detuneSlot  = 0.0f;     // -1..+1: where this copy sits in the Detune spread
        float panSlot     = 0.0f;     // -1..+1: where it sits in the stereo spread (times Width)
        float spreadPitch = 0.0f;     // -1..+1, fixed: its Voice Spread offsets
        float spreadCutoff = 0.0f;
        double pitchRatio = 1.0;      // frequency ratio from Detune and Spread (updated every block)
        float  cutoffRatio = 1.0f;    // cutoff ratio from Spread
        float  dcLevel = 0.0f;        // the constant part of the oscillators' sum, taken out (see getOscillators)
        VoiceFilter::Coefficients coeffs;   // used when Voice Spread moves this copy's cutoff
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
    bool   osc2Synced = false;                           // Osc 2 starts over with every cycle of Osc 1
    juce::SmoothedValue<float> smoothedRing;             // 0..1: Osc 2 fades into Osc 1 x Osc 2
    juce::SmoothedValue<float> smoothedFm;               // 0..1: Osc 2 modulates Osc 1's frequency
    float  fmLevel = -1.0f;                              // the FM amount after modulation, smoothed; -1: jump to the next one
    float  fmCoeff = 1.0f;
    float  dcCoeff = 0.0f;                               // how fast dcLevel follows

    // Sub-oscillator: one per voice (not unisoned), follows Osc 1's pitch (and copy 0's Voice Spread offset)
    Oscillator subOsc;
    VoiceFilter subFilter;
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
