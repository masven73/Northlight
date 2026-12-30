#include "PluginProcessor.h"
#include "ParameterLayout.h"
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

void NorthlightProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->prepare (sampleRate, samplesPerBlock);

    arpeggiator.prepare (sampleRate);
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

    // The host's tempo, for the arpeggiator and the synced LFOs and delay (the last one known, or 120 BPM if the host never
    // gives one), and where it is in the song while it plays, for the arpeggiator and LFOs that are synced and run free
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

    const auto& notes = arpeggiator.process (midi, buffer.getNumSamples(), tempo, songPosition);   // off: midi itself
    synth.renderNextBlock (buffer, notes, 0, buffer.getNumSamples());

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
