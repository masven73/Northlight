#include "PluginProcessor.h"
#include "PluginEditor.h"

SimpleSynthProcessor::SimpleSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    gain = apvts.getRawParameterValue ("gain");

    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new SynthVoice (apvts, synth.getModWheel()));

    synth.addSound (new SynthSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout SimpleSynthProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // New waveforms go at the end: presets and projects store the index
    const StringArray waveNames { "Sine", "Saw", "Square", "Triangle", "Pulse", "Noise" };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Waveform", waveNames, 1));

    // Only used by the Pulse waveform. 50 % = square, smaller = thinner and more nasal.
    // Each oscillator has its own (Osc 2's is defined further down).
    const auto pulseWidthRange = NormalisableRange<float> (0.05f, 0.95f);
    const auto pulseWidthAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const String& text) { return text.getFloatValue() / 100.0f; });

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "pulseWidth", 1 }, "Pulse Width",
                                                        pulseWidthRange, 0.25f, pulseWidthAttributes));

    // Readable value text (shown in the GUI and in the DAW), plus parsing of typed-in text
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

    const auto percentAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const String& text) { return text.getFloatValue() / 100.0f; });

    const auto decimalAttributes = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, 2); });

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

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc2Wave", 1 }, "Osc 2 Waveform", waveNames, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "osc2PulseWidth", 1 }, "Osc 2 Pulse Width",
                                                        pulseWidthRange, 0.25f, pulseWidthAttributes));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "osc2Octave", 1 }, "Osc 2 Octave",   -2,  2, 0, signedInt ("oct")));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "osc2Semi", 1 },   "Osc 2 Semitone", -12, 12, 0, signedInt ("st")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "osc2Detune", 1 }, "Osc 2 Detune",
                                                        NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 7.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return (v > 0.0f ? "+" : "") + String (v, 1) + " ct";
                                                            })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "osc2Mix", 1 }, "Osc 2 Mix",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
                                                            .withValueFromStringFunction ([] (const String& text) { return text.getFloatValue() / 100.0f; })));

    // Skew 0.3 gives finer resolution at short times
    auto timeRange = NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 },  "Attack",  timeRange, 0.01f, timeAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 },   "Decay",   timeRange, 0.2f,  timeAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "sustain", 1 }, "Sustain",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.8f, percentAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", timeRange, 0.3f,  timeAttributes));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Cutoff",
                                                        NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), 5000.0f,
                                                        cutoffAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "resonance", 1 }, "Resonance",
                                                        NormalisableRange<float> (0.1f, 5.0f, 0.0f, 0.5f), 0.707f,
                                                        decimalAttributes));

    // Filter envelope: how far it moves the cutoff, in octaves (negative = sweeps down).
    // 0 by default, so the sound only changes once you turn it.
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "filterEnvAmount", 1 }, "Filter Env Amount",
                                                        NormalisableRange<float> (-5.0f, 5.0f, 0.01f), 0.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return (v > 0.0f ? "+" : "") + String (v, 1) + " oct";
                                                            })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "filterAttack", 1 },  "Filter Attack",  timeRange, 0.01f, timeAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "filterDecay", 1 },   "Filter Decay",   timeRange, 0.4f,  timeAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "filterSustain", 1 }, "Filter Sustain",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.3f, percentAttributes));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "filterRelease", 1 }, "Filter Release", timeRange, 0.3f,  timeAttributes));

    // Pitch wheel range in semitones (each direction)
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "bendRange", 1 }, "Bend Range", 1, 24, 2,
                                                      AudioParameterIntAttributes()
                                                          .withStringFromValueFunction ([] (int v, int) { return String (v) + " st"; })));

    // Speed of the vibrato that the mod wheel fades in
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "vibRate", 1 }, "Vibrato Rate",
                                                        NormalisableRange<float> (1.0f, 12.0f), 5.5f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " Hz"; })));

    // LFO. Depth 0 by default, so older presets and projects sound unchanged.
    // Choice order must match the enums in SynthVoice.
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfoShape", 1 }, "LFO Shape",
                                                         StringArray { "Sine", "Triangle", "Saw", "Square", "Random" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfoTarget", 1 }, "LFO Target",
                                                         StringArray { "Cutoff", "Pitch", "Volume", "Pulse Width" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "lfoRate", 1 }, "LFO Rate",
                                                        NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f), 2.0f,
                                                        AudioParameterFloatAttributes()
                                                            .withStringFromValueFunction ([] (float v, int)
                                                            {
                                                                return String (v, v < 1.0f ? 2 : 1) + " Hz";
                                                            })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "lfoDepth", 1 }, "LFO Depth",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.0f, percentAttributes));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "gain", 1 }, "Gain",
                                                        NormalisableRange<float> (-48.0f, 0.0f), -12.0f,
                                                        dbAttributes));
    return layout;
}

void SimpleSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->prepare (sampleRate, samplesPerBlock);

    smoothedGain.reset (sampleRate, 0.02);
    smoothedGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gain->load()));
}

bool SimpleSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void SimpleSynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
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

    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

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

void SimpleSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SimpleSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SimpleSynthProcessor::createEditor()
{
    return new SimpleSynthEditor (*this);
}

// Called by JUCE to create the plugin instance
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleSynthProcessor();
}
