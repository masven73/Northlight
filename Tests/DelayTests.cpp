#include "TestHelpers.h"
#include "DSP/Effects/Delay.h"

using namespace TestHelpers;

namespace
{
    // Runs a stereo signal through the delay and returns the whole output
    juce::AudioBuffer<float> runDelay (Delay& delay, int numSamples, const std::function<float (int)>& input)
    {
        juce::AudioBuffer<float> out (2, numSamples);
        for (int start = 0; start < numSamples; start += testBlockSize)
        {
            const int n = juce::jmin (testBlockSize, numSamples - start);
            juce::AudioBuffer<float> block (2, n);
            for (int i = 0; i < n; ++i)
                block.setSample (0, i, input (start + i)), block.setSample (1, i, input (start + i));

            delay.process (block);

            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, start, block, ch, 0, n);
        }
        return out;
    }

    float impulse (int sample) { return sample == 0 ? 1.0f : 0.0f; }

    // A short 200 Hz burst: a smooth signal the Tone filter barely touches
    float burst (int sample)
    {
        return sample < 960 ? (float) std::sin (juce::MathConstants<double>::twoPi * 200.0 * sample / testSampleRate) : 0.0f;
    }

    float peakIn (const juce::AudioBuffer<float>& buffer, int channel, double fromSeconds, double toSeconds)
    {
        const int from = seconds (fromSeconds);
        const int to   = juce::jmin (buffer.getNumSamples(), seconds (toSeconds));
        return to > from ? buffer.getMagnitude (channel, from, to - from) : 0.0f;
    }

    int peakPosition (const juce::AudioBuffer<float>& buffer, int channel)
    {
        const auto* data = buffer.getReadPointer (channel);
        int best = 0;
        for (int i = 1; i < buffer.getNumSamples(); ++i)
            if (std::abs (data[i]) > std::abs (data[best]))
                best = i;
        return best;
    }
}

//==============================================================================
class DelayTests : public juce::UnitTest
{
public:
    DelayTests() : juce::UnitTest ("Delay", "DSP") {}

    void runTest() override
    {
        beginTest ("Mix 0 leaves the sound untouched");
        {
            Delay delay;
            delay.setParameters (DelayMode::pingPong, 300.0f, 0.8f, 5000.0f, 0.0f);
            delay.prepare (testSampleRate, testBlockSize);

            juce::Random random (3);
            std::vector<float> input ((size_t) seconds (1.0));
            for (auto& v : input)
                v = random.nextFloat() * 2.0f - 1.0f;

            const auto out = runDelay (delay, (int) input.size(), [&] (int i) { return input[(size_t) i]; });

            int changed = 0;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < out.getNumSamples(); ++i)
                    changed += juce::exactlyEqual (out.getSample (ch, i), input[(size_t) i]) ? 0 : 1;
            expectEquals (changed, 0, "samples changed");
        }

        beginTest ("The echo comes after the Time setting");
        {
            Delay delay;
            delay.setParameters (DelayMode::stereo, 100.0f, 0.0f, 20000.0f, 1.0f);   // echo only
            delay.prepare (testSampleRate, testBlockSize);

            const auto out = runDelay (delay, seconds (0.3), impulse);
            for (int ch = 0; ch < 2; ++ch)
                expect (std::abs (peakPosition (out, ch) - seconds (0.1)) <= 2,
                        "channel " + juce::String (ch) + ": echo at sample " + juce::String (peakPosition (out, ch)));
        }

        beginTest ("Each echo is Feedback times the one before");
        {
            Delay delay;
            delay.setParameters (DelayMode::stereo, 200.0f, 0.5f, 20000.0f, 1.0f);
            delay.prepare (testSampleRate, testBlockSize);

            const auto out = runDelay (delay, seconds (1.0), burst);
            const float first  = peakIn (out, 0, 0.15, 0.35);
            const float second = peakIn (out, 0, 0.35, 0.55);
            const float third  = peakIn (out, 0, 0.55, 0.75);
            expectWithinAbsoluteError (second / first, 0.5f, 0.05f, "second/first echo");
            expectWithinAbsoluteError (third / second, 0.5f, 0.05f, "third/second echo");
        }

        beginTest ("Ping-Pong: echoes alternate left, right, left");
        {
            Delay delay;
            delay.setParameters (DelayMode::pingPong, 200.0f, 0.5f, 20000.0f, 1.0f);
            delay.prepare (testSampleRate, testBlockSize);

            const auto out = runDelay (delay, seconds (1.0), burst);
            // echo 1 around 0.2 s, echo 2 around 0.4 s, echo 3 around 0.6 s
            expect (peakIn (out, 0, 0.15, 0.35) > 0.3f,  "echo 1 should be on the left");
            expect (peakIn (out, 1, 0.15, 0.35) < 0.01f, "echo 1 should not be on the right");
            expect (peakIn (out, 1, 0.35, 0.55) > 0.1f,  "echo 2 should be on the right");
            expect (peakIn (out, 0, 0.35, 0.55) < 0.01f, "echo 2 should not be on the left");
            expect (peakIn (out, 0, 0.55, 0.75) > 0.05f, "echo 3 should be back on the left");
        }

        beginTest ("Tone darkens each repeat");
        {
            // A high tone (8 kHz) through a 1 kHz Tone filter loses much more than through 20 kHz
            auto echoLevel = [] (float toneHz)
            {
                Delay delay;
                delay.setParameters (DelayMode::stereo, 100.0f, 0.0f, toneHz, 1.0f);
                delay.prepare (testSampleRate, testBlockSize);
                const auto out = runDelay (delay, seconds (0.3), [] (int i)
                {
                    return i < 2400 ? (float) std::sin (juce::MathConstants<double>::twoPi * 8000.0 * i / testSampleRate) : 0.0f;
                });
                return peakIn (out, 0, 0.1, 0.2);
            };

            expect (echoLevel (1000.0f) < 0.3f * echoLevel (20000.0f), "Tone at 1 kHz should cut an 8 kHz echo a lot");
        }

        beginTest ("Maximum feedback with a constant input doesn't build up");
        {
            Delay delay;
            delay.setParameters (DelayMode::pingPong, 50.0f, 0.9f, 20000.0f, 0.5f);
            delay.prepare (testSampleRate, testBlockSize);

            const auto out = runDelay (delay, seconds (10.0), [] (int i)
            {
                return (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / testSampleRate);
            });

            bool finite = true;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < out.getNumSamples(); ++i)
                    finite = finite && std::isfinite (out.getSample (ch, i));

            const float early = juce::jmax (peakIn (out, 0, 4.0, 6.0), peakIn (out, 1, 4.0, 6.0));
            const float late  = juce::jmax (peakIn (out, 0, 8.0, 10.0), peakIn (out, 1, 8.0, 10.0));
            expect (finite, "NaN or infinity in the output");
            expect (late <= early * 1.05f, "level still rising: " + juce::String (early) + " -> " + juce::String (late));
        }

        beginTest ("The echoes fade below -60 dB within the reported tail");
        for (const float feedback : { 0.0f, 0.5f, 0.9f })
        {
            Delay delay;
            delay.setParameters (DelayMode::pingPong, 250.0f, feedback, 20000.0f, 1.0f);
            delay.prepare (testSampleRate, testBlockSize);

            const auto tail = Delay::getTailSeconds (250.0f, feedback);
            const auto out  = runDelay (delay, seconds (tail + 0.5), burst);
            const float peak  = juce::jmax (out.getMagnitude (0, 0, out.getNumSamples()), out.getMagnitude (1, 0, out.getNumSamples()));
            const float after = juce::jmax (peakIn (out, 0, tail + 0.02, tail + 0.5), peakIn (out, 1, tail + 0.02, tail + 0.5));
            expect (after < peak * 0.001f, "feedback " + juce::String (feedback) + ": still at "
                                               + juce::String (juce::Decibels::gainToDecibels (after / peak), 1) + " dB after "
                                               + juce::String (tail, 2) + " s");
        }

        beginTest ("Changing Time while echoing stays smooth (no NaN, no jumps)");
        {
            Delay delay;
            delay.setParameters (DelayMode::stereo, 100.0f, 0.6f, 8000.0f, 0.5f);
            delay.prepare (testSampleRate, testBlockSize);

            juce::AudioBuffer<float> block (2, testBlockSize);
            float peak = 0.0f;
            bool finite = true;
            for (int b = 0; b < 400; ++b)
            {
                if (b % 50 == 0)
                    delay.setParameters (DelayMode::stereo, b % 100 == 0 ? 1500.0f : 20.0f, 0.6f, 8000.0f, 0.5f);

                for (int i = 0; i < testBlockSize; ++i)
                    block.setSample (0, i, burst ((b * testBlockSize + i) % 4800)), block.setSample (1, i, block.getSample (0, i));

                delay.process (block);
                for (int ch = 0; ch < 2; ++ch)
                {
                    finite = finite && std::isfinite (block.getMagnitude (ch, 0, testBlockSize));
                    peak = juce::jmax (peak, block.getMagnitude (ch, 0, testBlockSize));
                }
            }

            expect (finite, "NaN or infinity in the output");
            expect (peak < 4.0f, "peak " + juce::String (peak));
        }
    }
};

static DelayTests delayTests;
