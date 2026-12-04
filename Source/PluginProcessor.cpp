#include "PluginProcessor.h"
#include "SynthVoice.h"

SimpleSynthProcessor::SimpleSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    gain = apvts.getRawParameterValue ("gain");

    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new SynthVoice (apvts));

    synth.addSound (new SynthSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout SimpleSynthProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Waveform",
                                                         StringArray { "Sine", "Saw", "Square" }, 1));

    // Skew 0.3 ger finare upplösning vid korta tider
    auto timeRange = NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 },  "Attack",  timeRange, 0.01f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 },   "Decay",   timeRange, 0.2f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "sustain", 1 }, "Sustain",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", timeRange, 0.3f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Cutoff",
                                                        NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), 5000.0f,
                                                        AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "resonance", 1 }, "Resonance",
                                                        NormalisableRange<float> (0.1f, 5.0f, 0.0f, 0.5f), 0.707f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "gain", 1 }, "Gain",
                                                        NormalisableRange<float> (-48.0f, 0.0f), -12.0f,
                                                        AudioParameterFloatAttributes().withLabel ("dB")));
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

    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    // Mjuk volymändring, undviker klick när reglaget dras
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

// JUCE anropar denna för att skapa plugin-instansen
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleSynthProcessor();
}
