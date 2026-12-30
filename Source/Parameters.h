#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// Parameter IDs, used everywhere a parameter is looked up (processor, voice, editor, presets).
// A typo in one of these names is a compile error instead of a crash at startup.
//
// Never change the text of an ID: presets and DAW projects store parameters by ID.
namespace ParamID
{
    // Osc 1
    inline constexpr const char* wave           = "wave";
    inline constexpr const char* pulseWidth     = "pulseWidth";

    // Osc 2
    inline constexpr const char* osc2Wave       = "osc2Wave";
    inline constexpr const char* osc2PulseWidth = "osc2PulseWidth";
    inline constexpr const char* osc2Octave     = "osc2Octave";
    inline constexpr const char* osc2Semi       = "osc2Semi";
    inline constexpr const char* osc2Detune     = "osc2Detune";
    inline constexpr const char* osc2Mix        = "osc2Mix";

    // Amp envelope
    inline constexpr const char* attack         = "attack";
    inline constexpr const char* decay          = "decay";
    inline constexpr const char* sustain        = "sustain";
    inline constexpr const char* release        = "release";

    // Filter and filter envelope
    inline constexpr const char* cutoff          = "cutoff";
    inline constexpr const char* resonance       = "resonance";
    inline constexpr const char* filterEnvAmount = "filterEnvAmount";
    inline constexpr const char* filterAttack    = "filterAttack";
    inline constexpr const char* filterDecay     = "filterDecay";
    inline constexpr const char* filterSustain   = "filterSustain";
    inline constexpr const char* filterRelease   = "filterRelease";

    // LFO 1
    inline constexpr const char* lfoShape       = "lfoShape";
    inline constexpr const char* lfoTarget      = "lfoTarget";
    inline constexpr const char* lfoRate        = "lfoRate";
    inline constexpr const char* lfoDepth       = "lfoDepth";

    // Chorus
    inline constexpr const char* chorusRate     = "chorusRate";
    inline constexpr const char* chorusDepth    = "chorusDepth";
    inline constexpr const char* chorusMix      = "chorusMix";

    // Delay
    inline constexpr const char* delayMode      = "delayMode";
    inline constexpr const char* delayTime      = "delayTime";
    inline constexpr const char* delayFeedback  = "delayFeedback";
    inline constexpr const char* delayTone      = "delayTone";
    inline constexpr const char* delayMix       = "delayMix";

    // Reverb
    inline constexpr const char* reverbSize     = "reverbSize";
    inline constexpr const char* reverbDamping  = "reverbDamping";
    inline constexpr const char* reverbMix      = "reverbMix";

    // Wheels and output
    inline constexpr const char* bendRange      = "bendRange";
    inline constexpr const char* vibRate        = "vibRate";
    inline constexpr const char* gain           = "gain";

    // Voice (added after 1.0.0)
    inline constexpr const char* voiceMode      = "voiceMode";
    inline constexpr const char* glide          = "glide";

    // Filter extras (added after 1.0.0)
    inline constexpr const char* filterType     = "filterType";
    inline constexpr const char* filterDrive    = "filterDrive";
    inline constexpr const char* filterVelocity = "filterVelocity";

    // Amp envelope extra (added after 1.0.0)
    inline constexpr const char* ampVelocity    = "ampVelocity";

    // Pitch envelope (added in 1.2.0)
    inline constexpr const char* pitchEnvAmount = "pitchEnvAmount";
    inline constexpr const char* pitchEnvDecay  = "pitchEnvDecay";

    // Tempo sync (added in 1.2.0): Off, or a note length (SyncDivision)
    inline constexpr const char* lfoSync        = "lfoSync";
    inline constexpr const char* delaySync      = "delaySync";

    // Filter slope (added in 1.2.0)
    inline constexpr const char* filterSlope    = "filterSlope";

    // Envelope curves and filter key tracking (added in 1.3.0)
    inline constexpr const char* ampEnvCurve    = "ampEnvCurve";
    inline constexpr const char* filterEnvCurve = "filterEnvCurve";
    inline constexpr const char* filterKeyTrack = "filterKeyTrack";

    // Unison and voice spread (added in 1.3.0)
    inline constexpr const char* unisonVoices   = "unisonVoices";
    inline constexpr const char* unisonDetune   = "unisonDetune";
    inline constexpr const char* unisonWidth    = "unisonWidth";
    inline constexpr const char* voiceSpread    = "voiceSpread";
    inline constexpr const char* unisonPhase    = "unisonPhase";

    // Chorus mode (added in 1.3.0)
    inline constexpr const char* chorusMode     = "chorusMode";

    // Sub-oscillator (added in 1.3.0)
    inline constexpr const char* subWave        = "subWave";
    inline constexpr const char* subOctave      = "subOctave";
    inline constexpr const char* subMix         = "subMix";

    // Osc 2 with Osc 1: hard sync, ring modulation and FM (added in 1.4.0)
    inline constexpr const char* osc2Sync       = "osc2Sync";
    inline constexpr const char* osc2Ring       = "osc2Ring";
    inline constexpr const char* osc2Fm         = "osc2Fm";

    // Pitch envelope extras (added in 1.4.0)
    inline constexpr const char* pitchEnvTarget = "pitchEnvTarget";
    inline constexpr const char* pitchEnvAttack = "pitchEnvAttack";

    // LFO extras, and LFO 2 (added in 1.4.0). The older "lfo..." IDs above are LFO 1's.
    inline constexpr const char* lfoFree        = "lfoFree";
    inline constexpr const char* lfoFadeIn      = "lfoFadeIn";
    inline constexpr const char* lfo2Shape      = "lfo2Shape";
    inline constexpr const char* lfo2Target     = "lfo2Target";
    inline constexpr const char* lfo2Sync       = "lfo2Sync";
    inline constexpr const char* lfo2Rate       = "lfo2Rate";
    inline constexpr const char* lfo2FadeIn     = "lfo2FadeIn";
    inline constexpr const char* lfo2Depth      = "lfo2Depth";
    inline constexpr const char* lfo2Free       = "lfo2Free";

    // Arpeggiator (added in 1.5.0)
    inline constexpr const char* arpOn          = "arpOn";
    inline constexpr const char* arpHold        = "arpHold";
    inline constexpr const char* arpMode        = "arpMode";
    inline constexpr const char* arpRange       = "arpRange";
    inline constexpr const char* arpSync        = "arpSync";
    inline constexpr const char* arpRate        = "arpRate";
    inline constexpr const char* arpGate        = "arpGate";

    // Voice drift (added in 1.5.0)
    inline constexpr const char* voiceDrift     = "voiceDrift";

    // Noise next to the oscillators (added in 1.5.0)
    inline constexpr const char* noiseMix       = "noiseMix";
}

//==============================================================================
// A parameter's current value, for reading on the audio thread (fetch it once, in a constructor).
// Every ID above must be in the processor's parameter layout.
inline std::atomic<float>* getRawParameter (juce::AudioProcessorValueTreeState& state, const char* id)
{
    auto* value = state.getRawParameterValue (id);
    jassert (value != nullptr);   // an ID missing from createParameterLayout()
    return value;
}

//==============================================================================
// Menu choices. Each enum and its names list must stay in the same order.
// New choices go at the end: presets and DAW projects store the index.

struct Waveform
{
    enum Type : int { sine, saw, square, triangle, pulse, noise, count };
    static inline const juce::StringArray names { "Sine", "Saw", "Square", "Triangle", "Pulse", "Noise" };
};

struct LfoShape
{
    enum Type : int { sine, triangle, saw, square, randomSteps, sawDown, smoothRandom, count };   // saw: "Saw Up", randomSteps: "Random" in the menu
    static inline const juce::StringArray names { "Sine", "Triangle", "Saw Up", "Square", "Random", "Saw Down", "Smooth Rnd" };
};

struct LfoTarget
{
    enum Type : int { cutoff, pitch, volume, pulseWidth, osc2Pitch, fm, pan, count };
    static inline const juce::StringArray names { "Cutoff", "Pitch", "Volume", "Pulse Width", "Osc 2 Pitch", "FM", "Pan" };
};

// What the pitch envelope moves: the whole note, only Osc 2 (sweeps the tone when Osc 2 is synced), or the FM amount
struct PitchEnvTarget
{
    enum Type : int { bothOscs, osc2, fm, count };
    static inline const juce::StringArray names { "Osc 1+2", "Osc 2", "FM" };
};

struct DelayMode
{
    enum Type : int { stereo, pingPong, count };
    static inline const juce::StringArray names { "Stereo", "Ping-Pong" };
};

struct VoiceMode
{
    enum Type : int { poly, mono, legato, count };
    static inline const juce::StringArray names { "Poly", "Mono", "Legato" };
};

struct FilterType
{
    enum Type : int { lowPass, highPass, bandPass, count };
    static inline const juce::StringArray names { "Low-pass", "High-pass", "Band-pass" };
};

struct FilterSlope
{
    enum Type : int { db12, db24, count };
    static inline const juce::StringArray names { "12 dB", "24 dB" };
};

// Envelope curve: Linear (straight lines, as before 1.3.0) or Analog (exponential, like an analog synth's)
struct EnvCurve
{
    enum Type : int { linear, analog, count };
    static inline const juce::StringArray names { "Linear", "Analog" };
};

// How unison copies start a note: Random (each somewhere in its cycle: smooth, for pads and supersaws)
// or Same (all together: a punchy attack and a solid low end, for basses and plucks)
struct UnisonPhase
{
    enum Type : int { randomStart, syncedStart, count };   // syncedStart: "Same" in the menu; not random/sync: POSIX functions (Clang -Wshadow)
    static inline const juce::StringArray names { "Random", "Same" };
};

// Chorus: Classic (the Rate and Depth knobs), or one of three fixed modes modelled on the Roland Juno-60's
// chorus buttons (I, II, and both pressed together)
struct ChorusMode
{
    enum Type : int { classic, one, two, oneAndTwo, count };
    static inline const juce::StringArray names { "Classic", "I", "II", "I+II" };
};

// Sub-oscillator waveform and how far below Osc 1 it plays
struct SubWave
{
    enum Type : int { square, sine, count };
    static inline const juce::StringArray names { "Square", "Sine" };
};

struct SubOctave
{
    enum Type : int { down1, down2, count };
    static inline const juce::StringArray names { "-1 oct", "-2 oct" };
};

// The order the arpeggiator plays the held keys in, and over how many octaves
struct ArpMode
{
    enum Type : int { up, down, upDown, randomOrder, count };
    static inline const juce::StringArray names { "Up", "Down", "Up+Down", "Random" };
};

struct ArpRange
{
    enum Type : int { oneOctave, twoOctaves, threeOctaves, count };
    static inline const juce::StringArray names { "1 oct", "2 oct", "3 oct" };
};

// Tempo sync for the LFOs, Delay and arpeggiator: Off (their Rate / Time control applies), or a note length at the host's tempo.
// T = triplet (2/3 as long), D = dotted (1.5 times as long). Shortest to longest.
struct SyncDivision
{
    enum Type : int { off, thirtySecond, sixteenthTriplet, sixteenth, eighthTriplet, sixteenthDotted, eighth,
                      quarterTriplet, eighthDotted, quarter, halfTriplet, quarterDotted, half, halfDotted,
                      oneBar, twoBars, fourBars, count };
    static inline const juce::StringArray names { "Off", "1/32", "1/16 T", "1/16", "1/8 T", "1/16 D", "1/8",
                                                  "1/4 T", "1/8 D", "1/4", "1/2 T", "1/4 D", "1/2", "1/2 D",
                                                  "1 bar", "2 bars", "4 bars" };

    // Used when the host doesn't give a tempo (the standalone app)
    static constexpr double defaultTempo = 120.0;

    // Length in quarter notes (beats); 0 for Off
    static double getBeats (int division) noexcept
    {
        static constexpr double beats[] { 0.0, 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.375, 0.5,
                                          2.0 / 3.0, 0.75, 1.0, 4.0 / 3.0, 1.5, 2.0, 3.0,
                                          4.0, 8.0, 16.0 };
        static_assert (std::size (beats) == count);
        return division > off && division < count ? beats[division] : 0.0;
    }

    // One cycle per note length (division must not be Off)
    static double getHz (int division, double bpm) noexcept { return bpm / (60.0 * getBeats (division)); }
    static double getMs (int division, double bpm) noexcept { return getBeats (division) * 60000.0 / bpm; }
};
