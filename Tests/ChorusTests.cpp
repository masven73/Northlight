#include "TestHelpers.h"
#include "DSP/Effects/Chorus.h"

using namespace TestHelpers;

namespace
{
    // Fills both channels with the same signal, like the synth's voices do
    void fillMono (juce::AudioBuffer<float>& buffer, const std::function<float (int)>& signal, int offset = 0)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float v = signal (offset + i);
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.setSample (ch, i, v);
        }
    }

    float sineAt (int sample) { return (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * sample / testSampleRate); }
}

//==============================================================================
class ChorusTests : public juce::UnitTest
{
public:
    ChorusTests() : juce::UnitTest ("Chorus", "DSP") {}

    void runTest() override
    {
        beginTest ("Mix 0 leaves the sound untouched");
        {
            Chorus chorus;
            chorus.setParameters (0.8f, 1.0f, 0.0f);
            chorus.prepare (testSampleRate, testBlockSize);

            juce::Random random (1);
            int changed = 0;
            for (int block = 0; block < 20; ++block)
            {
                juce::AudioBuffer<float> buffer (2, testBlockSize), original (2, testBlockSize);
                fillMono (buffer, [&] (int) { return random.nextFloat() * 2.0f - 1.0f; });
                original.makeCopyOf (buffer);

                chorus.process (buffer);

                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < testBlockSize; ++i)
                        if (! juce::exactlyEqual (buffer.getSample (ch, i), original.getSample (ch, i)))
                            ++changed;
            }
            expectEquals (changed, 0, "samples changed");
        }

        beginTest ("With Depth 0 the delayed copy sits 7 ms behind");
        {
            Chorus chorus;
            chorus.setParameters (0.8f, 0.0f, 1.0f);   // only the delayed signal, no movement
            chorus.prepare (testSampleRate, testBlockSize);

            juce::AudioBuffer<float> buffer (2, 1024);
            buffer.clear();
            buffer.setSample (0, 0, 1.0f);   // a click at the start
            buffer.setSample (1, 0, 1.0f);
            chorus.process (buffer);

            const int peakAt = (int) std::distance (buffer.getReadPointer (0),
                                                    std::max_element (buffer.getReadPointer (0), buffer.getReadPointer (0) + 1024));
            expect (std::abs (peakAt - (int) (0.007 * testSampleRate)) <= 1, "click came out at sample " + juce::String (peakAt));
        }

        beginTest ("A mono input comes out wide (left and right differ)");
        {
            Chorus chorus;
            chorus.setParameters (0.8f, 0.5f, 0.5f);
            chorus.prepare (testSampleRate, testBlockSize);

            double difference = 0.0, level = 0.0;
            for (int block = 0; block < 100; ++block)
            {
                juce::AudioBuffer<float> buffer (2, testBlockSize);
                fillMono (buffer, sineAt, block * testBlockSize);
                chorus.process (buffer);

                for (int i = 0; i < testBlockSize; ++i)
                {
                    difference += std::abs (buffer.getSample (0, i) - buffer.getSample (1, i));
                    level      += std::abs (buffer.getSample (0, i));
                }
            }

            expect (difference > 0.05 * level, "left and right are almost the same");
        }

        beginTest ("Output stays finite and bounded, also when the knobs jump");
        {
            Chorus chorus;
            chorus.prepare (testSampleRate, testBlockSize);
            juce::Random random (2);
            float peak = 0.0f;
            bool finite = true;

            for (int block = 0; block < 200; ++block)
            {
                chorus.setParameters (0.1f + random.nextFloat() * 4.9f, random.nextFloat(), random.nextFloat());
                juce::AudioBuffer<float> buffer (2, testBlockSize);
                fillMono (buffer, sineAt, block * testBlockSize);
                chorus.process (buffer);

                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < testBlockSize; ++i)
                    {
                        const auto v = buffer.getSample (ch, i);
                        finite = finite && std::isfinite (v);
                        peak = juce::jmax (peak, std::abs (v));
                    }
            }

            expect (finite, "NaN or infinity in the output");
            expect (peak <= 1.5f, "peak " + juce::String (peak) + " from a full-scale input");
        }

        beginTest ("Goes silent within its tail length after the input stops");
        {
            Chorus chorus;
            chorus.setParameters (5.0f, 1.0f, 1.0f);
            chorus.prepare (testSampleRate, testBlockSize);

            juce::AudioBuffer<float> buffer (2, testBlockSize);
            for (int block = 0; block < 10; ++block)
            {
                fillMono (buffer, sineAt, block * testBlockSize);
                chorus.process (buffer);
            }

            // Silence in: the delayed copy must be gone after the longest delay
            const int tail = (int) std::ceil (Chorus::maxDelaySeconds * testSampleRate) + 4;
            juce::AudioBuffer<float> silence (2, tail + testBlockSize);
            silence.clear();
            chorus.process (silence);

            float after = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                after = juce::jmax (after, silence.getMagnitude (ch, tail, testBlockSize));

            expect (juce::exactlyEqual (after, 0.0f), "still sounding " + juce::String (Chorus::maxDelaySeconds * 1000.0) + " ms after the input stopped");
        }

        beginTest ("Works on a mono buffer");
        {
            Chorus chorus;
            chorus.setParameters (0.8f, 0.5f, 0.5f);
            chorus.prepare (testSampleRate, testBlockSize);

            juce::AudioBuffer<float> buffer (1, testBlockSize);
            fillMono (buffer, sineAt);
            chorus.process (buffer);
            expect (std::isfinite (buffer.getMagnitude (0, 0, testBlockSize)));
        }

        beginTest ("In the synth: Chorus Mix makes a note stereo, Mix 0 keeps it mono");
        {
            expect (juce::exactlyEqual (stereoDifference (0.0f), 0.0), "Mix 0 should give identical left and right");
            expect (stereoDifference (0.5f) > 0.01, "Mix 0.5 should make left and right differ");
        }
    }

private:
    // Plays one note through the whole processor and returns how much left and right differ
    static double stereoDifference (float chorusMix)
    {
        NorthlightProcessor processor;
        setValue (processor, ParamID::chorusMix, chorusMix);
        processor.prepareToPlay (testSampleRate, testBlockSize);

        juce::AudioBuffer<float> buffer (2, testBlockSize);
        auto midi = noteOns ({ 60 });
        double difference = 0.0, level = 0.0;

        for (int block = 0; block < 50; ++block)
        {
            processor.processBlock (buffer, midi);
            midi.clear();

            for (int i = 0; i < testBlockSize; ++i)
            {
                difference += std::abs (buffer.getSample (0, i) - buffer.getSample (1, i));
                level      += std::abs (buffer.getSample (0, i));
            }
        }

        return level > 0.0 ? difference / level : 0.0;
    }
};

static ChorusTests chorusTests;
