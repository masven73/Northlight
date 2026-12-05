#include "TestHelpers.h"
#include "DSP/Effects/Reverb.h"

using namespace TestHelpers;

namespace
{
    // Runs a short burst (same on both channels) through the reverb, then silence
    juce::AudioBuffer<float> runReverb (Reverb& reverb, int numSamples, int burstSamples = 2400)
    {
        juce::AudioBuffer<float> out (2, numSamples);
        juce::Random random (4);

        for (int start = 0; start < numSamples; start += testBlockSize)
        {
            const int n = juce::jmin (testBlockSize, numSamples - start);
            juce::AudioBuffer<float> block (2, n);
            for (int i = 0; i < n; ++i)
            {
                const float v = start + i < burstSamples ? random.nextFloat() * 2.0f - 1.0f : 0.0f;
                block.setSample (0, i, v);
                block.setSample (1, i, v);
            }

            reverb.process (block);

            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, start, block, ch, 0, n);
        }
        return out;
    }

    float peakIn (const juce::AudioBuffer<float>& buffer, double fromSeconds, double toSeconds)
    {
        const int from = seconds (fromSeconds);
        const int to   = juce::jmin (buffer.getNumSamples(), seconds (toSeconds));
        if (to <= from)
            return 0.0f;
        return juce::jmax (buffer.getMagnitude (0, from, to - from), buffer.getMagnitude (1, from, to - from));
    }
}

//==============================================================================
class ReverbTests : public juce::UnitTest
{
public:
    ReverbTests() : juce::UnitTest ("Reverb", "DSP") {}

    void runTest() override
    {
        beginTest ("Mix 0 leaves the sound untouched");
        {
            Reverb reverb;
            reverb.setParameters (0.9f, 0.2f, 0.0f);
            reverb.prepare (testSampleRate);

            juce::Random random (5);
            int changed = 0;
            for (int b = 0; b < 50; ++b)
            {
                juce::AudioBuffer<float> block (2, testBlockSize), original (2, testBlockSize);
                for (int i = 0; i < testBlockSize; ++i)
                {
                    const float v = random.nextFloat() * 2.0f - 1.0f;
                    block.setSample (0, i, v);
                    block.setSample (1, i, v);
                }
                original.makeCopyOf (block);

                reverb.process (block);

                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < testBlockSize; ++i)
                        changed += block.getSample (ch, i) != original.getSample (ch, i) ? 1 : 0;
            }
            expectEquals (changed, 0, "samples changed");
        }

        beginTest ("A mono input comes out wide (left and right differ)");
        {
            Reverb reverb;
            reverb.setParameters (0.6f, 0.5f, 1.0f);
            reverb.prepare (testSampleRate);

            const auto out = runReverb (reverb, seconds (1.0));
            double difference = 0.0, level = 0.0;
            for (int i = seconds (0.1); i < out.getNumSamples(); ++i)
            {
                difference += std::abs (out.getSample (0, i) - out.getSample (1, i));
                level      += std::abs (out.getSample (0, i));
            }
            expect (difference > 0.2 * level, "left and right are almost the same");
        }

        beginTest ("A bigger Size rings longer");
        {
            auto levelAfterOneSecond = [] (float size)
            {
                Reverb reverb;
                reverb.setParameters (size, 0.3f, 1.0f);
                reverb.prepare (testSampleRate);
                const auto out = runReverb (reverb, seconds (1.5));
                return peakIn (out, 1.0, 1.5) / peakIn (out, 0.0, 0.3);
            };

            expect (levelAfterOneSecond (0.9f) > 10.0f * levelAfterOneSecond (0.3f));
        }

        // A big room fed a long, loud input builds up well above the input level (that's how Freeverb
        // works, and why the Gain knob comes after it); what must not happen is endless growth.
        // The presets are checked for clipping in the preset tests.
        beginTest ("At the largest size with a long loud input, the level settles (finite, no runaway)");
        {
            Reverb reverb;
            reverb.setParameters (1.0f, 0.0f, 1.0f);
            reverb.prepare (testSampleRate);

            const auto out = runReverb (reverb, seconds (6.0), seconds (6.0));   // full-scale noise all the way
            bool finite = true;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < out.getNumSamples(); ++i)
                    finite = finite && std::isfinite (out.getSample (ch, i));

            auto rms = [&] (double from, double to)
            {
                return juce::jmax (out.getRMSLevel (0, seconds (from), seconds (to - from)),
                                   out.getRMSLevel (1, seconds (from), seconds (to - from)));
            };

            expect (finite, "NaN or infinity in the output");
            expect (rms (5.0, 6.0) < rms (3.0, 4.0) * 1.1f,
                    "level still rising: " + juce::String (rms (3.0, 4.0)) + " -> " + juce::String (rms (5.0, 6.0)));
            logMessage ("    steady level (RMS) " + juce::String (juce::Decibels::gainToDecibels (rms (5.0, 6.0)), 1)
                        + " dBFS, from full-scale noise at " + juce::String (juce::Decibels::gainToDecibels (0.577f), 1) + " dBFS RMS");
        }

        beginTest ("The reverb fades below -60 dB within the reported tail");
        for (const float size : { 0.2f, 0.6f, 1.0f })
        {
            Reverb reverb;
            reverb.setParameters (size, 0.0f, 1.0f);   // no damping: the slowest decay
            reverb.prepare (testSampleRate);

            const auto tail = Reverb::getTailSeconds (size);
            const auto out  = runReverb (reverb, seconds (tail + 0.5));
            const float peak  = peakIn (out, 0.0, 0.5);
            const float after = peakIn (out, tail, tail + 0.5);
            expect (after < peak * 0.001f, "size " + juce::String (size) + ": still at "
                                               + juce::String (juce::Decibels::gainToDecibels (after / peak), 1) + " dB after "
                                               + juce::String (tail, 2) + " s");
        }
    }
};

static ReverbTests reverbTests;

//==============================================================================
// The whole effect chain inside the synth: tail length reported to the host
class EffectChainTests : public juce::UnitTest
{
public:
    EffectChainTests() : juce::UnitTest ("Effect chain", "DSP") {}

    void runTest() override
    {
        beginTest ("No tail with every effect off; the tail grows with delay and reverb");
        NorthlightProcessor processor;
        expectEquals (processor.getTailLengthSeconds(), 0.0);

        setValue (processor, ParamID::delayMix, 0.3f);
        setValue (processor, ParamID::delayTime, 500.0f);
        setValue (processor, ParamID::delayFeedback, 0.5f);
        const auto withDelay = processor.getTailLengthSeconds();
        expectWithinAbsoluteError (withDelay, Delay::getTailSeconds (500.0f, 0.5f), 0.001);

        setValue (processor, ParamID::reverbMix, 0.3f);
        setValue (processor, ParamID::reverbSize, 0.8f);
        expectWithinAbsoluteError (processor.getTailLengthSeconds(), withDelay + Reverb::getTailSeconds (0.8f), 0.001);

        beginTest ("In the synth, each effect at Mix 0 changes nothing");
        // With all three effects' other knobs moved but Mix 0, a note must come out exactly mono (no chorus/ping-pong/reverb width)
        NorthlightProcessor dry;
        setValue (dry, ParamID::delayTime, 300.0f);
        setValue (dry, ParamID::reverbSize, 0.9f);
        setValue (dry, ParamID::chorusDepth, 1.0f);
        dry.prepareToPlay (testSampleRate, testBlockSize);

        juce::AudioBuffer<float> buffer (2, testBlockSize);
        auto midi = noteOns ({ 60 });
        int different = 0;
        for (int b = 0; b < 50; ++b)
        {
            dry.processBlock (buffer, midi);
            midi.clear();
            for (int i = 0; i < testBlockSize; ++i)
                different += buffer.getSample (0, i) != buffer.getSample (1, i) ? 1 : 0;
        }
        expectEquals (different, 0, "left and right differ");
    }
};

static EffectChainTests effectChainTests;
