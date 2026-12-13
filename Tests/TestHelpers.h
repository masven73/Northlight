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

    //==============================================================================
    // A recorded channel, and ways to measure it. Times are in seconds after 'start' (a sample index,
    // e.g. what Recorder::play() returned).
    struct Recording
    {
        std::vector<float> samples;

        // Range from 'from' to 'to' seconds after 'start'
        std::pair<int, int> range (int start, double from, double to) const
        {
            return { start + seconds (from), juce::jmin ((int) samples.size(), start + seconds (to)) };
        }

        // Pitch from upward zero crossings (only meaningful for a single sine)
        double frequency (int start, double from, double to) const
        {
            const auto [begin, end] = range (start, from, to);
            double first = -1.0, last = -1.0;
            int crossings = 0;
            for (int i = begin + 1; i < end; ++i)
            {
                const float a = samples[(size_t) i - 1], b = samples[(size_t) i];
                if (a < 0.0f && b >= 0.0f)
                {
                    const double t = (i - 1) + a / (a - b);   // interpolated crossing point
                    if (first < 0.0) first = t;
                    last = t;
                    ++crossings;
                }
            }
            return crossings < 2 ? 0.0 : (crossings - 1) * testSampleRate / (last - first);
        }

        // Amplitude of one frequency (Goertzel), to tell notes apart in a chord
        double toneLevel (int start, double from, double to, double hz) const
        {
            const auto [begin, end] = range (start, from, to);
            const double coeff = 2.0 * std::cos (juce::MathConstants<double>::twoPi * hz / testSampleRate);
            double s1 = 0.0, s2 = 0.0;
            for (int i = begin; i < end; ++i)
            {
                const double s0 = samples[(size_t) i] + coeff * s1 - s2;
                s2 = s1;
                s1 = s0;
            }
            const double power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
            return 2.0 * std::sqrt (juce::jmax (0.0, power)) / juce::jmax (1, end - begin);
        }

        float peak (int start, double from, double to) const
        {
            const auto [begin, end] = range (start, from, to);
            float p = 0.0f;
            for (int i = begin; i < end; ++i)
                p = juce::jmax (p, std::abs (samples[(size_t) i]));
            return p;
        }

        // Largest jump between neighbouring samples: a click shows up as a big one
        float largestStep (int start, double from, double to) const
        {
            const auto [begin, end] = range (start, from, to);
            float step = 0.0f;
            for (int i = juce::jmax (1, begin); i < end; ++i)
                step = juce::jmax (step, std::abs (samples[(size_t) i] - samples[(size_t) i - 1]));
            return step;
        }
    };

    // Plays notes through the processor and records the left channel (and the right one, in 'right')
    struct Recorder : Recording
    {
        explicit Recorder (NorthlightProcessor& p) : processor (p) {}

        // Plays for 'duration' seconds, with the given MIDI at the start. Returns where this part starts.
        int play (double duration, const juce::MidiBuffer& events = {})
        {
            const int start = (int) samples.size();
            auto midi = events;
            juce::AudioBuffer<float> buffer (2, testBlockSize);

            for (int done = 0, total = seconds (duration); done < total; done += testBlockSize)
            {
                const int n = juce::jmin (testBlockSize, total - done);
                buffer.setSize (2, n, false, false, true);
                processor.processBlock (buffer, midi);
                midi.clear();
                samples.insert (samples.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + n);
                right.samples.insert (right.samples.end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + n);
            }
            return start;
        }

        NorthlightProcessor& processor;
        Recording right;
    };
}
