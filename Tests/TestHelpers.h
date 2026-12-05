#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Helpers shared by the tests: change parameters and play notes through the real processor.
namespace TestHelpers
{
    inline juce::RangedAudioParameter& getParameter (NorthlightProcessor& processor, const char* id)
    {
        auto* param = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (id));
        jassert (param != nullptr);
        return *param;
    }

    // Real value (seconds, Hz, menu index, ...), not 0..1
    inline float getValue (NorthlightProcessor& processor, const char* id)
    {
        auto& param = getParameter (processor, id);
        return param.convertFrom0to1 (param.getValue());
    }

    inline void setValue (NorthlightProcessor& processor, const char* id, float realValue)
    {
        auto& param = getParameter (processor, id);
        param.setValueNotifyingHost (param.convertTo0to1 (realValue));
    }

    // All parameter values, normalised 0..1, in the processor's order
    inline std::vector<float> getAllValues (NorthlightProcessor& processor)
    {
        std::vector<float> values;
        for (auto* p : processor.getParameters())
            values.push_back (p->getValue());
        return values;
    }

    //==============================================================================
    // What came out while rendering
    struct RenderStats
    {
        float peak       = 0.0f;    // loudest sample, absolute
        bool  allFinite  = true;    // no NaN or infinity anywhere
        int   numSamples = 0;
    };

    // Renders numSamples of output, with the given MIDI events at the start of the first block
    inline RenderStats render (NorthlightProcessor& processor, int numSamples, const juce::MidiBuffer& startEvents = {},
                               int blockSize = 512)
    {
        RenderStats stats;
        juce::AudioBuffer<float> buffer (2, blockSize);
        auto midi = startEvents;

        for (int done = 0; done < numSamples; done += blockSize)
        {
            const int n = juce::jmin (blockSize, numSamples - done);
            buffer.setSize (2, n, false, false, true);
            processor.processBlock (buffer, midi);
            midi.clear();

            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                const auto* data = buffer.getReadPointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    const auto v = data[i];
                    if (! std::isfinite (v))
                        stats.allFinite = false;
                    else
                        stats.peak = juce::jmax (stats.peak, std::abs (v));
                }
            }

            stats.numSamples += n;
        }

        return stats;
    }

    inline juce::MidiBuffer noteOns (std::initializer_list<int> notes, juce::uint8 velocity = 100)
    {
        juce::MidiBuffer midi;
        for (auto note : notes)
            midi.addEvent (juce::MidiMessage::noteOn (1, note, velocity), 0);
        return midi;
    }

    inline juce::MidiBuffer noteOffs (std::initializer_list<int> notes)
    {
        juce::MidiBuffer midi;
        for (auto note : notes)
            midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
        return midi;
    }

    constexpr double testSampleRate = 48000.0;
    constexpr int    testBlockSize  = 512;

    inline int seconds (double s) { return (int) (s * testSampleRate); }
}
