#include "PluginProcessor.h"
#include "SwitchParameter.h"
#include "GUI/PluginEditor.h"

NorthlightProcessor::NorthlightProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      synth (apvts)
{
    gain = getRawParameter (apvts, ParamID::gain);

    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new SynthVoice (voiceParameters, synth.getModWheel(), synth.getLfoClocks(), i));

    synth.addSound (new SynthSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout NorthlightProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // The menu names come from Parameters.h, in the same order as the enums the voice uses
    jassert (Waveform::names.size()  == Waveform::count);
    jassert (LfoShape::names.size()  == LfoShape::count);
    jassert (LfoTarget::names.size() == LfoTarget::count);
    jassert (PitchEnvTarget::names.size() == PitchEnvTarget::count);
    jassert (SyncDivision::names.size() == SyncDivision::count);
    jassert (DelayMode::names.size() == DelayMode::count);
    jassert (VoiceMode::names.size() == VoiceMode::count);
    jassert (FilterType::names.size() == FilterType::count);
    jassert (FilterSlope::names.size() == FilterSlope::count);
    jassert (EnvCurve::names.size() == EnvCurve::count);
    jassert (UnisonPhase::names.size() == UnisonPhase::count);
    jassert (ChorusMode::names.size() == ChorusMode::count);
    jassert (SubWave::names.size() == SubWave::count);
    jassert (SubOctave::names.size() == SubOctave::count);

    // Readable value text (shown in the GUI and in the DAW), plus parsing of typed-in text
    const auto percentAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const String& text) { return text.getFloatValue() / 100.0f; });

    // Most mix, depth and amount knobs: 0..1, shown as 0..100 %
    auto addPercent = [&] (const char* id, int versionHint, const char* name, float defaultValue)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, versionHint }, name,
                                                            NormalisableRange<float> (0.0f, 1.0f), defaultValue, percentAttributes));
    };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::wave, 1 }, "Waveform", Waveform::names, Waveform::saw));

    // Only used by the Pulse waveform. 50 % = square, smaller = thinner and more nasal.
    // Each oscillator has its own (Osc 2's is defined further down).
    const auto pulseWidthRange = NormalisableRange<float> (0.05f, 0.95f);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::pulseWidth, 1 }, "Pulse Width",
                                                        pulseWidthRange, 0.25f, percentAttributes));

    const auto timeAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int)
        {
            return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s";
        })
        .withValueFromStringFunction ([] (const String& text)
        {
            const auto v = text.getFloatValue();
            return text.containsIgnoreCase ("ms") ? v / 1000.0f : v;
        });

    const auto cutoffAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int)
        {
            return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz";
        })
        .withValueFromStringFunction ([] (const String& text)
        {
            const auto v = text.getFloatValue();
            return text.containsIgnoreCase ("k") ? v * 1000.0f : v;
        });

    const auto dbAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; });

    // Oscillator 2. Mix 0 by default, so older presets and projects sound unchanged.
    // Detune defaults to +7 cents, so turning Mix up sounds wide straight away.
    const auto signedInt = [] (const String& unit)
    {
        return AudioParameterIntAttributes().withStringFromValueFunction ([unit] (int v, int)
        {
            return (v > 0 ? "+" : "") + String (v) + " " + unit;
        });
    };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::osc2Wave, 1 }, "Osc 2 Waveform", Waveform::names, Waveform::saw));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::osc2PulseWidth, 1 }, "Osc 2 Pulse Width",
                                                        pulseWidthRange, 0.25f, percentAttributes));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::osc2Octave, 1 }, "Osc 2 Octave",   -2,  2, 0, signedInt ("oct")));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::osc2Semi, 1 },   "Osc 2 Semitone", -12, 12, 0, signedInt ("st")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::osc2Detune, 1 }, "Osc 2 Detune",
                                                        NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 7.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return (v > 0.0f ? "+" : "") + String (v, 1) + " ct";
                                                            })));
    addPercent (ParamID::osc2Mix, 1, "Osc 2 Mix", 0.0f);

    // Skew 0.3 gives finer resolution at short times
    auto timeRange = NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::attack, 1 },  "Attack",  timeRange, 0.01f, timeAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::decay, 1 },   "Decay",   timeRange, 0.2f,  timeAttributes));
    addPercent (ParamID::sustain, 1, "Sustain", 0.8f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::release, 1 }, "Release", timeRange, 0.3f,  timeAttributes));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::cutoff, 1 }, "Cutoff",
                                                        NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), 5000.0f,
                                                        cutoffAttributes));
    // Resonance, shown as 0-100 % like on most synths. The value inside (stored in presets and projects) is the
    // filter's Q: 0 % is Q 0.707, flat up to the cutoff with no peak; 100 % is Q 5. The knob has the same feel as
    // the Q 0.707-5 part of the 1.0.0-1.3.0 knob. Values below 0.707 (possible up to 1.3.0) load as 0 %.
    const auto resonanceRange = NormalisableRange<float> (0.707f, 5.0f, 0.0f, 0.5f);
    const auto resonanceAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([resonanceRange] (float q, int)
        {
            return String (roundToInt (resonanceRange.convertTo0to1 (q) * 100.0f)) + " %";
        })
        .withValueFromStringFunction ([resonanceRange] (const String& text)
        {
            return resonanceRange.convertFrom0to1 (jlimit (0.0f, 1.0f, text.getFloatValue() / 100.0f));
        });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::resonance, 1 }, "Resonance",
                                                        resonanceRange, 0.707f, resonanceAttributes));

    // Filter envelope: how far it moves the cutoff, in octaves (negative = sweeps down).
    // 0 by default, so the sound only changes once you turn it.
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::filterEnvAmount, 1 }, "Filter Env Amount",
                                                        NormalisableRange<float> (-5.0f, 5.0f, 0.01f), 0.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return (v > 0.0f ? "+" : "") + String (v, 1) + " oct";
                                                            })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::filterAttack, 1 },  "Filter Attack",  timeRange, 0.01f, timeAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::filterDecay, 1 },   "Filter Decay",   timeRange, 0.4f,  timeAttributes));
    addPercent (ParamID::filterSustain, 1, "Filter Sustain", 0.3f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::filterRelease, 1 }, "Filter Release", timeRange, 0.3f,  timeAttributes));

    // Pitch wheel range in semitones (each direction)
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::bendRange, 1 }, "Bend Range", 1, 24, 2,
                                                      AudioParameterIntAttributes()
                                                          .withStringFromValueFunction ([] (int v, int) { return String (v) + " st"; })));

    // Speed of the vibrato that the mod wheel fades in
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::vibRate, 1 }, "Vibrato Rate",
                                                        NormalisableRange<float> (1.0f, 12.0f), 5.5f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " Hz"; })));

    // LFO 1 (named just "LFO" before 1.4.0). Depth 0 by default, so older presets and projects sound unchanged.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::lfoShape, 1 }, "LFO 1 Shape",
                                                         LfoShape::names, LfoShape::sine));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::lfoTarget, 1 }, "LFO 1 Target",
                                                         LfoTarget::names, LfoTarget::cutoff));
    const auto lfoRateRange      = NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f);
    const auto lfoRateAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::lfoRate, 1 }, "LFO 1 Rate",
                                                        lfoRateRange, 2.0f, lfoRateAttributes));
    addPercent (ParamID::lfoDepth, 1, "LFO 1 Depth", 0.0f);

    // Chorus. Mix 0 by default (off), so older presets and projects sound unchanged.
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::chorusRate, 1 }, "Chorus Rate",
                                                        NormalisableRange<float> (0.1f, 5.0f, 0.0f, 0.5f), 0.8f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " Hz"; })));
    addPercent (ParamID::chorusDepth, 1, "Chorus Depth", 0.5f);
    addPercent (ParamID::chorusMix, 1, "Chorus Mix", 0.0f);

    // Delay. Mix 0 by default (off).
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::delayMode, 1 }, "Delay Mode",
                                                         DelayMode::names, DelayMode::pingPong));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::delayTime, 1 }, "Delay Time",
                                                        NormalisableRange<float> (10.0f, 2000.0f, 0.0f, 0.4f), 375.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return v < 1000.0f ? String (roundToInt (v)) + " ms" : String (v / 1000.0f, 2) + " s";
                                                            })
                                                            .withValueFromStringFunction ([] (const String& text)
                                                            {
                                                                const auto v = text.getFloatValue();
                                                                return text.containsIgnoreCase ("ms") ? v : (text.containsIgnoreCase ("s") ? v * 1000.0f : v);
                                                            })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::delayFeedback, 1 }, "Delay Feedback",
                                                        NormalisableRange<float> (0.0f, 0.9f), 0.35f, percentAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::delayTone, 1 }, "Delay Tone",
                                                        NormalisableRange<float> (500.0f, 20000.0f, 0.0f, 0.3f), 6000.0f,
                                                        cutoffAttributes));
    addPercent (ParamID::delayMix, 1, "Delay Mix", 0.0f);

    // Reverb. Mix 0 by default (off).
    addPercent (ParamID::reverbSize, 1, "Reverb Size", 0.5f);
    addPercent (ParamID::reverbDamping, 1, "Reverb Damping", 0.5f);
    addPercent (ParamID::reverbMix, 1, "Reverb Mix", 0.0f);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::gain, 1 }, "Gain",
                                                        NormalisableRange<float> (-48.0f, 0.0f), -12.0f,
                                                        dbAttributes));

    // ---- Added after 1.0.0: version hint 2 ----

    // Voice mode and glide. Poly with Glide off by default, so older presets and projects play as before.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::voiceMode, 2 }, "Voice Mode",
                                                         VoiceMode::names, VoiceMode::poly));
    const auto offTimeAttributes = AudioParameterFloatAttributes()   // a time that can be 0: Off
                                       .withStringFromValueFunction ([] (float v, int)
                                       {
                                           if (v < 0.0005f)
                                               return String ("Off");
                                           return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s";
                                       })
                                       .withValueFromStringFunction ([] (const String& text)
                                       {
                                           const auto v = text.getFloatValue();
                                           return text.containsIgnoreCase ("ms") ? v / 1000.0f : v;   // "Off" reads as 0
                                       });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::glide, 2 }, "Glide",
                                                        NormalisableRange<float> (0.0f, 2.0f, 0.0f, 0.4f), 0.0f, offTimeAttributes));

    // Filter type, drive and velocity. Low-pass with Drive and Velocity at 0 by default: the 1.0.0 filter.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::filterType, 2 }, "Filter Type",
                                                         FilterType::names, FilterType::lowPass));
    addPercent (ParamID::filterDrive, 2, "Filter Drive", 0.0f);
    addPercent (ParamID::filterVelocity, 2, "Filter Velocity", 0.0f);

    // How much velocity sets the volume. 100 % by default: in 1.0.0 velocity always set the volume fully.
    addPercent (ParamID::ampVelocity, 2, "Amp Velocity", 1.0f);

    // ---- Added in 1.2.0: version hint 3 ----

    // Pitch envelope: each note starts Amount semitones away and falls (or rises) to its pitch,
    // getting there in about the Decay time. Amount 0 by default: off, as before.
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::pitchEnvAmount, 3 }, "Pitch Env Amount",
                                                        NormalisableRange<float> (-48.0f, 48.0f, 1.0f), 0.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                const int st = roundToInt (v);
                                                                return (st > 0 ? "+" : "") + String (st) + " st";
                                                            })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::pitchEnvDecay, 3 }, "Pitch Env Decay",
                                                        timeRange, 0.1f, timeAttributes));

    // Tempo sync: Off by default, so the Rate and Time knobs apply as before
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::lfoSync, 3 }, "LFO 1 Sync",
                                                         SyncDivision::names, SyncDivision::off));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::delaySync, 3 }, "Delay Sync",
                                                         SyncDivision::names, SyncDivision::off));

    // Filter slope: 12 dB per octave by default, the filter as before. 24 dB adds a second filter stage.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::filterSlope, 3 }, "Filter Slope",
                                                         FilterSlope::names, FilterSlope::db12));

    // ---- Added in 1.3.0: version hint 4 ----

    // Envelope curves: Linear by default, the envelopes as before. Analog falls fast right after the peak (snappier).
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::ampEnvCurve, 4 }, "Amp Env Curve",
                                                         EnvCurve::names, EnvCurve::linear));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::filterEnvCurve, 4 }, "Filter Env Curve",
                                                         EnvCurve::names, EnvCurve::linear));

    // Key Track: how much the cutoff follows the played note (100 % = exactly, 0 = not at all, as before)
    addPercent (ParamID::filterKeyTrack, 4, "Filter Key Track", 0.0f);

    // Unison: copies of the oscillators (and filter) per note. 1 by default: off, as before.
    // Detune and Width only act with 2 or more copies, so their defaults are set to sound good straight away.
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::unisonVoices, 4 }, "Unison Voices", 1, 8, 1,
                                                      AudioParameterIntAttributes()
                                                          .withStringFromValueFunction ([] (int v, int)
                                                          {
                                                              return v <= 1 ? String ("Off") : String (v);
                                                          })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::unisonDetune, 4 }, "Unison Detune",
                                                        NormalisableRange<float> (0.0f, 50.0f, 0.1f, 0.5f), 15.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return String (v, 1) + " ct";
                                                            })));
    addPercent (ParamID::unisonWidth, 4, "Unison Width", 0.5f);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::unisonPhase, 4 }, "Unison Phase",
                                                         UnisonPhase::names, UnisonPhase::randomStart));

    // Chorus mode: Classic by default, the chorus as before
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::chorusMode, 4 }, "Chorus Mode",
                                                         ChorusMode::names, ChorusMode::classic));

    // Sub-oscillator: one or two octaves below Osc 1. Mix 0 by default: off, as before.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::subWave, 4 }, "Sub Wave",
                                                         SubWave::names, SubWave::square));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::subOctave, 4 }, "Sub Octave",
                                                         SubOctave::names, SubOctave::down1));
    addPercent (ParamID::subMix, 4, "Sub Mix", 0.0f);

    // Voice Spread: small fixed differences between the voices (and unison copies), like an analog synth's.
    // 0 by default: every voice identical, as before.
    addPercent (ParamID::voiceSpread, 4, "Voice Spread", 0.0f);

    // Osc 2 with Osc 1: hard sync, ring modulation and FM (added in 1.4.0). Off by default.
    layout.add (std::make_unique<SwitchParameter> (ParameterID { ParamID::osc2Sync, 5 }, "Osc 2 Sync", false));
    addPercent (ParamID::osc2Ring, 5, "Osc 2 Ring", 0.0f);
    addPercent (ParamID::osc2Fm,   5, "Osc 2 FM",   0.0f);

    // Pitch envelope: both oscillators and no Attack by default, as before
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::pitchEnvTarget, 5 }, "Pitch Env Target",
                                                         PitchEnvTarget::names, PitchEnvTarget::bothOscs));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::pitchEnvAttack, 5 }, "Pitch Env Attack",
                                                        NormalisableRange<float> (0.0f, 5.0f, 0.0f, 0.3f), 0.0f, offTimeAttributes));

    // Both LFOs: Free off (they restart with each note) and no Fade In by default, as before
    const auto fadeInRange = NormalisableRange<float> (0.0f, 5.0f, 0.0f, 0.3f);
    layout.add (std::make_unique<SwitchParameter> (ParameterID { ParamID::lfoFree, 5 }, "LFO 1 Free", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::lfoFadeIn, 5 }, "LFO 1 Fade In",
                                                        fadeInRange, 0.0f, offTimeAttributes));

    // LFO 2: the same as LFO 1. Depth 0 by default: off. It starts on Pitch, so turning Depth up gives a second movement.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::lfo2Shape, 5 }, "LFO 2 Shape",
                                                         LfoShape::names, LfoShape::sine));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::lfo2Target, 5 }, "LFO 2 Target",
                                                         LfoTarget::names, LfoTarget::pitch));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::lfo2Sync, 5 }, "LFO 2 Sync",
                                                         SyncDivision::names, SyncDivision::off));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::lfo2Rate, 5 }, "LFO 2 Rate",
                                                        lfoRateRange, 2.0f, lfoRateAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::lfo2FadeIn, 5 }, "LFO 2 Fade In",
                                                        fadeInRange, 0.0f, offTimeAttributes));
    addPercent (ParamID::lfo2Depth, 5, "LFO 2 Depth", 0.0f);
    layout.add (std::make_unique<SwitchParameter> (ParameterID { ParamID::lfo2Free, 5 }, "LFO 2 Free", false));
    return layout;
}

void NorthlightProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->prepare (sampleRate, samplesPerBlock);

    effects.prepare (sampleRate, samplesPerBlock);

    smoothedGain.reset (sampleRate, 0.02);
    smoothedGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gain->load()));
}

bool NorthlightProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void NorthlightProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Add notes from the on-screen keyboard (and light up keys for incoming MIDI)
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

    // Wheels moved on screen become MIDI messages (channel 1, same as the on-screen keyboard)
    if (pitchWheelChanged.exchange (false))
        midi.addEvent (juce::MidiMessage::pitchWheel (1, pitchWheelValue), 0);

    if (modWheelChanged.exchange (false))
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, modWheelValue), 0);

    // Remember wheel positions from a hardware controller, so the on-screen wheels follow
    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();

        if (msg.isPitchWheel())
            pitchWheelValue = msg.getPitchWheelValue();
        else if (msg.isControllerOfType (1))
            modWheelValue = msg.getControllerValue();
        else if (msg.isResetAllControllers())
            modWheelValue = 0;
    }

    // The host's tempo, for the synced LFOs and delay (the last one known, or 120 BPM if the host never gives one),
    // and where it is in the song while it plays, for LFOs that are synced and run free
    juce::Optional<double> songPosition;
    if (auto* host = getPlayHead())
    {
        if (auto position = host->getPosition())
        {
            if (auto bpm = position->getBpm(); bpm.hasValue() && *bpm > 0.0)
                tempo = *bpm;

            if (position->getIsPlaying())
                songPosition = position->getPpqPosition();
        }
    }

    synth.updateLfoClocks (tempo, songPosition);
    effects.setTempo (tempo);

    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    effects.process (buffer);   // chorus -> delay -> reverb

    // Smooth gain changes, avoids clicks when the knob is moved
    smoothedGain.setTargetValue (juce::Decibels::decibelsToGain (gain->load()));
    if (smoothedGain.isSmoothing())
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const auto g = smoothedGain.getNextValue();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.getWritePointer (ch)[i] *= g;
        }
    }
    else
    {
        buffer.applyGain (smoothedGain.getTargetValue());
    }
}

void NorthlightProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void NorthlightProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* NorthlightProcessor::createEditor()
{
    return new NorthlightEditor (*this);
}

// Called by JUCE to create the plugin instance
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NorthlightProcessor();
}
