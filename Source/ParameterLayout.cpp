#include "ParameterLayout.h"
#include "Parameters.h"
#include "SwitchParameter.h"

using namespace juce;

namespace
{
    using Range      = NormalisableRange<float>;
    using Attributes = AudioParameterFloatAttributes;

    //==============================================================================
    // Readable value text (shown in the GUI and in the DAW), plus parsing of typed-in text

    Attributes percent()
    {
        return Attributes()
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
            .withValueFromStringFunction ([] (const String& text) { return text.getFloatValue() / 100.0f; });
    }

    String secondsToText (float v)
    {
        return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s";
    }

    float textToSeconds (const String& text)
    {
        const auto v = text.getFloatValue();
        return text.containsIgnoreCase ("ms") ? v / 1000.0f : v;
    }

    Attributes seconds()
    {
        return Attributes()
            .withStringFromValueFunction ([] (float v, int) { return secondsToText (v); })
            .withValueFromStringFunction (textToSeconds);
    }

    // A time that can be 0: Off
    Attributes secondsOrOff()
    {
        return Attributes()
            .withStringFromValueFunction ([] (float v, int) { return v < 0.0005f ? String ("Off") : secondsToText (v); })
            .withValueFromStringFunction (textToSeconds);   // "Off" reads as 0
    }

    Attributes milliseconds()
    {
        return Attributes()
            .withStringFromValueFunction ([] (float v, int)
            {
                return v < 1000.0f ? String (roundToInt (v)) + " ms" : String (v / 1000.0f, 2) + " s";
            })
            .withValueFromStringFunction ([] (const String& text)
            {
                const auto v = text.getFloatValue();
                return text.containsIgnoreCase ("ms") ? v : (text.containsIgnoreCase ("s") ? v * 1000.0f : v);
            });
    }

    // Filter frequencies: Hz or kHz
    Attributes frequency()
    {
        return Attributes()
            .withStringFromValueFunction ([] (float v, int)
            {
                return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz";
            })
            .withValueFromStringFunction ([] (const String& text)
            {
                const auto v = text.getFloatValue();
                return text.containsIgnoreCase ("k") ? v * 1000.0f : v;
            });
    }

    // A number with a unit. withPlus: "+7.0 ct" for values above 0
    Attributes number (int decimals, const String& unit, bool withPlus = false)
    {
        return Attributes().withStringFromValueFunction ([=] (float v, int)
        {
            return (withPlus && v > 0.0f ? "+" : "") + String (v, decimals) + " " + unit;
        });
    }

    AudioParameterIntAttributes wholeNumber (const String& unit, bool withPlus = false)
    {
        return AudioParameterIntAttributes().withStringFromValueFunction ([=] (int v, int)
        {
            return (withPlus && v > 0 ? "+" : "") + String (v) + " " + unit;
        });
    }

    //==============================================================================
    // Ranges used by several parameters. A skew below 1 gives finer resolution at the bottom of the knob.
    const Range pulseWidthRange { 0.05f, 0.95f };
    const Range timeRange       { 0.001f, 5.0f, 0.0f, 0.3f };
    const Range timeOrOffRange  { 0.0f,   5.0f, 0.0f, 0.3f };
    const Range lfoRateRange    { 0.05f, 20.0f, 0.0f, 0.3f };

    //==============================================================================
    // Adds parameters to the layout. hint: the version hint, see CLAUDE.md.
    struct Builder
    {
        AudioProcessorValueTreeState::ParameterLayout layout;

        void addFloat (const char* id, int hint, const char* name, Range range, float defaultValue, const Attributes& attributes)
        {
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, hint }, name, range, defaultValue, attributes));
        }

        // Most mix, depth and amount knobs: 0..1, shown as 0..100 %
        void addPercent (const char* id, int hint, const char* name, float defaultValue)
        {
            addFloat (id, hint, name, { 0.0f, 1.0f }, defaultValue, percent());
        }

        void addInt (const char* id, int hint, const char* name, int min, int max, int defaultValue, const AudioParameterIntAttributes& attributes)
        {
            layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, hint }, name, min, max, defaultValue, attributes));
        }

        void addMenu (const char* id, int hint, const char* name, const StringArray& choices, int defaultChoice)
        {
            layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, hint }, name, choices, defaultChoice));
        }

        void addSwitch (const char* id, int hint, const char* name)   // off by default
        {
            layout.add (std::make_unique<SwitchParameter> (ParameterID { id, hint }, name, false));
        }
    };

    //==============================================================================
    // 1.0.0: version hint 1

    void addOscillators (Builder& b)
    {
        // Pulse Width is only used by the Pulse waveform. 50 % = square, smaller = thinner and more nasal.
        b.addMenu  (ParamID::wave,       1, "Waveform",    Waveform::names, Waveform::saw);
        b.addFloat (ParamID::pulseWidth, 1, "Pulse Width", pulseWidthRange, 0.25f, percent());

        // Oscillator 2. Mix 0 by default, so older presets and projects sound unchanged.
        // Detune defaults to +7 cents, so turning Mix up sounds wide straight away.
        b.addMenu    (ParamID::osc2Wave,       1, "Osc 2 Waveform",    Waveform::names, Waveform::saw);
        b.addFloat   (ParamID::osc2PulseWidth, 1, "Osc 2 Pulse Width", pulseWidthRange, 0.25f, percent());
        b.addInt     (ParamID::osc2Octave,     1, "Osc 2 Octave",      -2,  2,  0, wholeNumber ("oct", true));
        b.addInt     (ParamID::osc2Semi,       1, "Osc 2 Semitone",    -12, 12, 0, wholeNumber ("st", true));
        b.addFloat   (ParamID::osc2Detune,     1, "Osc 2 Detune",      { -50.0f, 50.0f, 0.1f }, 7.0f, number (1, "ct", true));
        b.addPercent (ParamID::osc2Mix,        1, "Osc 2 Mix",         0.0f);
    }

    void addAmpEnvelope (Builder& b)
    {
        b.addFloat   (ParamID::attack,  1, "Attack",  timeRange, 0.01f, seconds());
        b.addFloat   (ParamID::decay,   1, "Decay",   timeRange, 0.2f,  seconds());
        b.addPercent (ParamID::sustain, 1, "Sustain", 0.8f);
        b.addFloat   (ParamID::release, 1, "Release", timeRange, 0.3f,  seconds());
    }

    void addFilter (Builder& b)
    {
        b.addFloat (ParamID::cutoff, 1, "Cutoff", { 20.0f, 20000.0f, 0.0f, 0.25f }, 5000.0f, frequency());

        // Resonance, shown as 0-100 % like on most synths. The value inside (stored in presets and projects) is the
        // filter's Q: 0 % is Q 0.707, flat up to the cutoff with no peak; 100 % is Q 5. The knob has the same feel as
        // the Q 0.707-5 part of the 1.0.0-1.3.0 knob. Values below 0.707 (possible up to 1.3.0) load as 0 %.
        const Range resonanceRange { 0.707f, 5.0f, 0.0f, 0.5f };
        b.addFloat (ParamID::resonance, 1, "Resonance", resonanceRange, 0.707f,
                    Attributes()
                        .withStringFromValueFunction ([resonanceRange] (float q, int)
                        {
                            return String (roundToInt (resonanceRange.convertTo0to1 (q) * 100.0f)) + " %";
                        })
                        .withValueFromStringFunction ([resonanceRange] (const String& text)
                        {
                            return resonanceRange.convertFrom0to1 (jlimit (0.0f, 1.0f, text.getFloatValue() / 100.0f));
                        }));
    }

    void addFilterEnvelope (Builder& b)
    {
        // Amount: how far it moves the cutoff, in octaves (negative = sweeps down).
        // 0 by default, so the sound only changes once you turn it.
        b.addFloat   (ParamID::filterEnvAmount, 1, "Filter Env Amount", { -5.0f, 5.0f, 0.01f }, 0.0f, number (1, "oct", true));
        b.addFloat   (ParamID::filterAttack,    1, "Filter Attack",     timeRange, 0.01f, seconds());
        b.addFloat   (ParamID::filterDecay,     1, "Filter Decay",      timeRange, 0.4f,  seconds());
        b.addPercent (ParamID::filterSustain,   1, "Filter Sustain",    0.3f);
        b.addFloat   (ParamID::filterRelease,   1, "Filter Release",    timeRange, 0.3f,  seconds());
    }

    void addWheels (Builder& b)
    {
        // Pitch wheel range in semitones (each direction), and the speed of the vibrato that the mod wheel fades in
        b.addInt   (ParamID::bendRange, 1, "Bend Range",   1, 24, 2, wholeNumber ("st"));
        b.addFloat (ParamID::vibRate,   1, "Vibrato Rate", { 1.0f, 12.0f }, 5.5f, number (1, "Hz"));
    }

    // LFO 1 (named just "LFO" before 1.4.0) and LFO 2 share this: more decimals for slow speeds
    Attributes lfoRate()
    {
        return Attributes().withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; });
    }

    void addLfo1 (Builder& b)
    {
        // Depth 0 by default, so older presets and projects sound unchanged
        b.addMenu    (ParamID::lfoShape,  1, "LFO 1 Shape",  LfoShape::names,  LfoShape::sine);
        b.addMenu    (ParamID::lfoTarget, 1, "LFO 1 Target", LfoTarget::names, LfoTarget::cutoff);
        b.addFloat   (ParamID::lfoRate,   1, "LFO 1 Rate",   lfoRateRange, 2.0f, lfoRate());
        b.addPercent (ParamID::lfoDepth,  1, "LFO 1 Depth",  0.0f);
    }

    void addEffects (Builder& b)   // each has Mix 0 by default: off
    {
        b.addFloat   (ParamID::chorusRate,  1, "Chorus Rate",  { 0.1f, 5.0f, 0.0f, 0.5f }, 0.8f, number (2, "Hz"));
        b.addPercent (ParamID::chorusDepth, 1, "Chorus Depth", 0.5f);
        b.addPercent (ParamID::chorusMix,   1, "Chorus Mix",   0.0f);

        b.addMenu    (ParamID::delayMode,     1, "Delay Mode",     DelayMode::names, DelayMode::pingPong);
        b.addFloat   (ParamID::delayTime,     1, "Delay Time",     { 10.0f, 2000.0f, 0.0f, 0.4f }, 375.0f, milliseconds());
        b.addFloat   (ParamID::delayFeedback, 1, "Delay Feedback", { 0.0f, 0.9f }, 0.35f, percent());
        b.addFloat   (ParamID::delayTone,     1, "Delay Tone",     { 500.0f, 20000.0f, 0.0f, 0.3f }, 6000.0f, frequency());
        b.addPercent (ParamID::delayMix,      1, "Delay Mix",      0.0f);

        b.addPercent (ParamID::reverbSize,    1, "Reverb Size",    0.5f);
        b.addPercent (ParamID::reverbDamping, 1, "Reverb Damping", 0.5f);
        b.addPercent (ParamID::reverbMix,     1, "Reverb Mix",     0.0f);
    }

    void addOutput (Builder& b)
    {
        b.addFloat (ParamID::gain, 1, "Gain", { -48.0f, 0.0f }, -12.0f, number (1, "dB"));
    }

    //==============================================================================
    // 1.1.0: version hint 2

    void addVoiceModes (Builder& b)
    {
        // Poly with Glide off by default, so older presets and projects play as before
        b.addMenu  (ParamID::voiceMode, 2, "Voice Mode", VoiceMode::names, VoiceMode::poly);
        b.addFloat (ParamID::glide,     2, "Glide",      { 0.0f, 2.0f, 0.0f, 0.4f }, 0.0f, secondsOrOff());
    }

    void addFilterTypeAndVelocity (Builder& b)
    {
        // Low-pass with Drive and Velocity at 0 by default: the 1.0.0 filter
        b.addMenu    (ParamID::filterType,     2, "Filter Type",     FilterType::names, FilterType::lowPass);
        b.addPercent (ParamID::filterDrive,    2, "Filter Drive",    0.0f);
        b.addPercent (ParamID::filterVelocity, 2, "Filter Velocity", 0.0f);

        // How much velocity sets the volume. 100 % by default: in 1.0.0 velocity always set the volume fully.
        b.addPercent (ParamID::ampVelocity, 2, "Amp Velocity", 1.0f);
    }

    //==============================================================================
    // 1.2.0: version hint 3

    void addPitchEnvelope (Builder& b)
    {
        // Each note starts Amount semitones away and falls (or rises) to its pitch, getting there in about the
        // Decay time. Amount 0 by default: off, as before.
        b.addFloat (ParamID::pitchEnvAmount, 3, "Pitch Env Amount", { -48.0f, 48.0f, 1.0f }, 0.0f,
                    Attributes().withStringFromValueFunction ([] (float v, int)
                    {
                        const int st = roundToInt (v);
                        return (st > 0 ? "+" : "") + String (st) + " st";
                    }));
        b.addFloat (ParamID::pitchEnvDecay, 3, "Pitch Env Decay", timeRange, 0.1f, seconds());
    }

    void addTempoSync (Builder& b)
    {
        // Off by default, so the Rate and Time knobs apply as before
        b.addMenu (ParamID::lfoSync,   3, "LFO 1 Sync", SyncDivision::names, SyncDivision::off);
        b.addMenu (ParamID::delaySync, 3, "Delay Sync", SyncDivision::names, SyncDivision::off);
    }

    void addFilterSlope (Builder& b)
    {
        // 12 dB per octave by default, the filter as before. 24 dB adds a second filter stage.
        b.addMenu (ParamID::filterSlope, 3, "Filter Slope", FilterSlope::names, FilterSlope::db12);
    }

    //==============================================================================
    // 1.3.0: version hint 4

    void addEnvelopeCurvesAndKeyTrack (Builder& b)
    {
        // Linear by default, the envelopes as before. Analog falls fast right after the peak (snappier).
        b.addMenu (ParamID::ampEnvCurve,    4, "Amp Env Curve",    EnvCurve::names, EnvCurve::linear);
        b.addMenu (ParamID::filterEnvCurve, 4, "Filter Env Curve", EnvCurve::names, EnvCurve::linear);

        // How much the cutoff follows the played note (100 % = exactly, 0 = not at all, as before)
        b.addPercent (ParamID::filterKeyTrack, 4, "Filter Key Track", 0.0f);
    }

    void addUnison (Builder& b)
    {
        // Copies of the oscillators (and filter) per note. 1 by default: off, as before.
        // Detune and Width only act with 2 or more copies, so their defaults are set to sound good straight away.
        b.addInt (ParamID::unisonVoices, 4, "Unison Voices", 1, 8, 1,
                  AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
                  {
                      return v <= 1 ? String ("Off") : String (v);
                  }));
        b.addFloat   (ParamID::unisonDetune, 4, "Unison Detune", { 0.0f, 50.0f, 0.1f, 0.5f }, 15.0f, number (1, "ct"));
        b.addPercent (ParamID::unisonWidth,  4, "Unison Width",  0.5f);
        b.addMenu    (ParamID::unisonPhase,  4, "Unison Phase",  UnisonPhase::names, UnisonPhase::randomStart);
    }

    void addChorusMode (Builder& b)
    {
        b.addMenu (ParamID::chorusMode, 4, "Chorus Mode", ChorusMode::names, ChorusMode::classic);   // the chorus as before
    }

    void addSubOscillator (Builder& b)
    {
        // One or two octaves below Osc 1. Mix 0 by default: off, as before.
        b.addMenu    (ParamID::subWave,   4, "Sub Wave",   SubWave::names,   SubWave::square);
        b.addMenu    (ParamID::subOctave, 4, "Sub Octave", SubOctave::names, SubOctave::down1);
        b.addPercent (ParamID::subMix,    4, "Sub Mix",    0.0f);
    }

    void addVoiceSpread (Builder& b)
    {
        // Small fixed differences between the voices (and unison copies), like an analog synth's.
        // 0 by default: every voice identical, as before.
        b.addPercent (ParamID::voiceSpread, 4, "Voice Spread", 0.0f);
    }

    //==============================================================================
    // 1.4.0: version hint 5

    void addOscillatorModulation (Builder& b)
    {
        // Osc 2 with Osc 1: hard sync, ring modulation and FM. Off by default.
        b.addSwitch  (ParamID::osc2Sync, 5, "Osc 2 Sync");
        b.addPercent (ParamID::osc2Ring, 5, "Osc 2 Ring", 0.0f);
        b.addPercent (ParamID::osc2Fm,   5, "Osc 2 FM",   0.0f);
    }

    void addPitchEnvelopeTargetAndAttack (Builder& b)
    {
        // Both oscillators and no Attack by default, as before
        b.addMenu  (ParamID::pitchEnvTarget, 5, "Pitch Env Target", PitchEnvTarget::names, PitchEnvTarget::bothOscs);
        b.addFloat (ParamID::pitchEnvAttack, 5, "Pitch Env Attack", timeOrOffRange, 0.0f, secondsOrOff());
    }

    void addLfo1FreeAndFadeIn (Builder& b)
    {
        // Free off (it restarts with each note) and no Fade In by default, as before
        b.addSwitch (ParamID::lfoFree,   5, "LFO 1 Free");
        b.addFloat  (ParamID::lfoFadeIn, 5, "LFO 1 Fade In", timeOrOffRange, 0.0f, secondsOrOff());
    }

    void addLfo2 (Builder& b)
    {
        // The same as LFO 1. Depth 0 by default: off. It starts on Pitch, so turning Depth up gives a second movement.
        b.addMenu    (ParamID::lfo2Shape,  5, "LFO 2 Shape",   LfoShape::names,     LfoShape::sine);
        b.addMenu    (ParamID::lfo2Target, 5, "LFO 2 Target",  LfoTarget::names,    LfoTarget::pitch);
        b.addMenu    (ParamID::lfo2Sync,   5, "LFO 2 Sync",    SyncDivision::names, SyncDivision::off);
        b.addFloat   (ParamID::lfo2Rate,   5, "LFO 2 Rate",    lfoRateRange, 2.0f, lfoRate());
        b.addFloat   (ParamID::lfo2FadeIn, 5, "LFO 2 Fade In", timeOrOffRange, 0.0f, secondsOrOff());
        b.addPercent (ParamID::lfo2Depth,  5, "LFO 2 Depth",   0.0f);
        b.addSwitch  (ParamID::lfo2Free,   5, "LFO 2 Free");
    }

    //==============================================================================
    // 1.5.0: version hint 6

    void addArpeggiator (Builder& b)
    {
        // Off by default. In steps of 1/16, so it follows the song as soon as it's switched on.
        b.addSwitch (ParamID::arpOn,    6, "Arp On");
        b.addSwitch (ParamID::arpHold,  6, "Arp Hold");
        b.addMenu   (ParamID::arpMode,  6, "Arp Mode",  ArpMode::names,      ArpMode::up);
        b.addMenu   (ParamID::arpRange, 6, "Arp Range", ArpRange::names,     ArpRange::oneOctave);
        b.addMenu   (ParamID::arpSync,  6, "Arp Sync",  SyncDivision::names, SyncDivision::sixteenth);
        b.addFloat  (ParamID::arpRate,  6, "Arp Rate",  { 0.5f, 20.0f, 0.0f, 0.4f }, 8.0f, number (1, "Hz"));   // steps per second
        b.addFloat  (ParamID::arpGate,  6, "Arp Gate",  { 0.05f, 1.0f }, 0.6f, percent());
    }

    void addVoiceDrift (Builder& b)
    {
        // 0 by default: every oscillator stays exactly in tune, as before
        b.addPercent (ParamID::voiceDrift, 6, "Voice Drift", 0.0f);
    }

    void addNoise (Builder& b)
    {
        // 0 by default: off, as before. Finer steps at the bottom: a few percent is enough for breath or air.
        b.addFloat (ParamID::noiseMix, 6, "Noise Mix", { 0.0f, 1.0f, 0.0f, 0.5f }, 0.0f, percent());
    }

    //==============================================================================
    // The menu names come from Parameters.h, in the same order as the enums the voice uses
    void checkMenuNames()
    {
        jassert (Waveform::names.size()       == Waveform::count);
        jassert (LfoShape::names.size()       == LfoShape::count);
        jassert (LfoTarget::names.size()      == LfoTarget::count);
        jassert (PitchEnvTarget::names.size() == PitchEnvTarget::count);
        jassert (SyncDivision::names.size()   == SyncDivision::count);
        jassert (DelayMode::names.size()      == DelayMode::count);
        jassert (VoiceMode::names.size()      == VoiceMode::count);
        jassert (FilterType::names.size()     == FilterType::count);
        jassert (FilterSlope::names.size()    == FilterSlope::count);
        jassert (EnvCurve::names.size()       == EnvCurve::count);
        jassert (UnisonPhase::names.size()    == UnisonPhase::count);
        jassert (ChorusMode::names.size()     == ChorusMode::count);
        jassert (SubWave::names.size()        == SubWave::count);
        jassert (SubOctave::names.size()      == SubOctave::count);
        jassert (ArpMode::names.size()        == ArpMode::count);
        jassert (ArpRange::names.size()       == ArpRange::count);
    }
}

//==============================================================================
// The order is the order hosts list the parameters in, and some may remember them by position: keep it, and add new
// parameters at the end, in a function of their own under their release.
AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    checkMenuNames();
    Builder b;

    // 1.0.0
    addOscillators (b);
    addAmpEnvelope (b);
    addFilter (b);
    addFilterEnvelope (b);
    addWheels (b);
    addLfo1 (b);
    addEffects (b);
    addOutput (b);

    // 1.1.0
    addVoiceModes (b);
    addFilterTypeAndVelocity (b);

    // 1.2.0
    addPitchEnvelope (b);
    addTempoSync (b);
    addFilterSlope (b);

    // 1.3.0
    addEnvelopeCurvesAndKeyTrack (b);
    addUnison (b);
    addChorusMode (b);
    addSubOscillator (b);
    addVoiceSpread (b);

    // 1.4.0
    addOscillatorModulation (b);
    addPitchEnvelopeTargetAndAttack (b);
    addLfo1FreeAndFadeIn (b);
    addLfo2 (b);

    // 1.5.0
    addArpeggiator (b);
    addVoiceDrift (b);
    addNoise (b);

    return std::move (b.layout);
}
