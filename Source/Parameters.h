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

    // LFO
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

    // Pitch envelope (added after 1.1.0)
    inline constexpr const char* pitchEnvAmount = "pitchEnvAmount";
    inline constexpr const char* pitchEnvDecay  = "pitchEnvDecay";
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
    enum Type : int { sine, triangle, saw, square, random, count };
    static inline const juce::StringArray names { "Sine", "Triangle", "Saw", "Square", "Random" };
};

struct LfoTarget
{
    enum Type : int { cutoff, pitch, volume, pulseWidth, count };
    static inline const juce::StringArray names { "Cutoff", "Pitch", "Volume", "Pulse Width" };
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
