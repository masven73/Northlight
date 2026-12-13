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

    // The fixed modes' delay over time, measured every 10 ms with a click (Mix 1: only the delayed copy).
    // Returns the delay in ms at each click, from the centroid of one channel's response (0 = left, 1 = right).
    std::vector<double> measureDelays (int mode, double durationSeconds, float rate = 0.8f, float depth = 0.5f, int channel = 0)
    {
        Chorus chorus;
        chorus.setParameters (rate, depth, 1.0f);
        chorus.setMode (mode);
        chorus.prepare (testSampleRate, testBlockSize);

        const int spacing = (int) (0.010 * testSampleRate);   // longer than the longest delay
        const int total   = (int) (durationSeconds * testSampleRate);
        juce::AudioBuffer<float> buffer (2, total);
        buffer.clear();
        for (int i = 0; i < total; i += spacing)
            for (int ch = 0; ch < 2; ++ch)
                buffer.setSample (ch, i, 1.0f);

        for (int start = 0; start < total; start += testBlockSize)
        {
            juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(), 2, start, juce::jmin (testBlockSize, total - start));
            chorus.process (block);
        }

        std::vector<double> delays;
        for (int click = 0; click + spacing < total; click += spacing)
        {
            double sum = 0.0, weighted = 0.0;
            for (int i = 0; i < spacing; ++i)
            {
                const double v = std::abs (buffer.getSample (channel, click + i));
                sum += v;
                weighted += v * i;
            }
            delays.push_back (sum > 0.0 ? weighted / sum / testSampleRate * 1000.0 : 0.0);
        }
        return delays;
    }

    // LFO cycles per second, from the delay track's upward crossings of its middle
    double sweepRate (const std::vector<double>& delays, double& lowest, double& highest)
    {
        lowest  = *std::min_element (delays.begin(), delays.end());
        highest = *std::max_element (delays.begin(), delays.end());
        const double middle = 0.5 * (lowest + highest);

        int first = -1, last = -1, crossings = 0;
        for (size_t i = 1; i < delays.size(); ++i)
            if (delays[i - 1] < middle && delays[i] >= middle)
            {
                if (first < 0) first = (int) i;
                last = (int) i;
                ++crossings;
            }
        return crossings < 2 ? 0.0 : (crossings - 1) / ((last - first) * 0.010);
    }

    // Level of one frequency in samples [begin, end), Hann-windowed: no leakage from a strong tone nearby
    // (the chorus sweep bends the pitch, so a plain measurement would smear the fundamental into its harmonics)
    double windowedLevel (const std::vector<float>& samples, int begin, int end, double hz)
    {
        const int n = end - begin;
        double re = 0.0, im = 0.0, windowSum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / (n - 1));
            const double phase = juce::MathConstants<double>::twoPi * hz * i / testSampleRate;
            re += w * samples[(size_t) (begin + i)] * std::cos (phase);
            im += w * samples[(size_t) (begin + i)] * std::sin (phase);
            windowSum += w;
        }
        return 2.0 * std::sqrt (re * re + im * im) / windowSum;
    }

    // Level of a sine through the chorus at Mix 1 (left channel), after it settles
    double wetLevel (int mode, double hz)
    {
        Chorus chorus;
        chorus.setParameters (0.8f, 0.5f, 1.0f);
        chorus.setMode (mode);
        chorus.prepare (testSampleRate, testBlockSize);

        double sum = 0.0;
        int count = 0;
        for (int block = 0; block < 100; ++block)
        {
            juce::AudioBuffer<float> buffer (2, testBlockSize);
            fillMono (buffer, [hz] (int n) { return 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * n / testSampleRate); },
                      block * testBlockSize);
            chorus.process (buffer);
            if (block >= 10)
                for (int i = 0; i < testBlockSize; ++i, ++count)
                    sum += buffer.getSample (0, i) * buffer.getSample (0, i);
        }
        return std::sqrt (sum / count);
    }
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

        beginTest ("Modes I, II, I+II: Mix 0 leaves the sound untouched");
        {
            for (int mode : { (int) ChorusMode::one, (int) ChorusMode::two, (int) ChorusMode::oneAndTwo })
            {
                Chorus chorus;
                chorus.setParameters (0.8f, 1.0f, 0.0f);
                chorus.setMode (mode);
                chorus.prepare (testSampleRate, testBlockSize);

                juce::Random random (3);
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
                expectEquals (changed, 0, ChorusMode::names[mode] + ": samples changed");
            }
        }

        beginTest ("Modes I, II, I+II sweep the delay at their own rate and range");
        {
            struct Expected { int mode; double rate, lowest, highest; };
            for (auto e : { Expected { ChorusMode::one, 0.513, 1.66, 5.35 },
                            Expected { ChorusMode::two, 0.863, 1.66, 5.35 },
                            Expected { ChorusMode::oneAndTwo, 9.75, 3.30, 3.70 } })
            {
                const auto delays = measureDelays (e.mode, 8.0);
                double lowest = 0.0, highest = 0.0;
                const double rate = sweepRate (delays, lowest, highest);
                const auto modeName = ChorusMode::names[e.mode];

                expectWithinAbsoluteError (rate, e.rate, e.rate * 0.03, modeName + ": sweep rate");
                // + the bucket-brigade filter's own small delay (two one-poles at 8 kHz, about 0.04 ms)
                expectWithinAbsoluteError (lowest,  e.lowest  + 0.04, 0.08, modeName + ": shortest delay");
                expectWithinAbsoluteError (highest, e.highest + 0.04, 0.08, modeName + ": longest delay");
            }
        }

        beginTest ("Modes I, II, I+II: the Rate and Depth knobs change nothing");
        {
            for (int mode : { (int) ChorusMode::one, (int) ChorusMode::two, (int) ChorusMode::oneAndTwo })
                expect (measureDelays (mode, 1.0, 0.1f, 0.0f) == measureDelays (mode, 1.0, 5.0f, 1.0f),
                        ChorusMode::names[mode] + " follows the knobs");
        }

        beginTest ("Modes I and II: the right side's delay sweeps against the left's (stereo, and still a chorus in mono)");
        {
            for (int mode : { (int) ChorusMode::one, (int) ChorusMode::two })
            {
                const auto left  = measureDelays (mode, 4.0, 0.8f, 0.5f, 0);
                const auto right = measureDelays (mode, 4.0, 0.8f, 0.5f, 1);

                // Opposite sweeps: the two delays always add up to the same total (shortest + longest)
                double lowestSum = 1.0e9, highestSum = 0.0, lowestLeft = 1.0e9, highestLeft = 0.0;
                for (size_t k = 0; k < left.size(); ++k)
                {
                    lowestSum   = juce::jmin (lowestSum,  left[k] + right[k]);
                    highestSum  = juce::jmax (highestSum, left[k] + right[k]);
                    lowestLeft  = juce::jmin (lowestLeft,  left[k]);
                    highestLeft = juce::jmax (highestLeft, left[k]);
                }
                const auto modeName = ChorusMode::names[mode];
                expectLessThan (highestSum - lowestSum, 0.1, modeName + ": left + right delay should stay constant (ms)");
                expectGreaterThan (highestLeft - lowestLeft, 3.0, modeName + ": the left delay should sweep (ms)");

                // Mono sum, delayed copies only: they add up instead of cancelling (the one-delay design this replaced gave 0).
                // At different delays they partly cancel now and then, as on the original: about 0.58 of one side here.
                Chorus chorus;
                chorus.setParameters (0.8f, 0.5f, 1.0f);
                chorus.setMode (mode);
                chorus.prepare (testSampleRate, testBlockSize);
                double monoLevel = 0.0, leftLevel = 0.0;
                for (int block = 0; block < 100; ++block)
                {
                    juce::AudioBuffer<float> buffer (2, testBlockSize);
                    fillMono (buffer, sineAt, block * testBlockSize);
                    chorus.process (buffer);
                    for (int n = 0; n < testBlockSize; ++n)
                    {
                        monoLevel += std::abs (0.5f * (buffer.getSample (0, n) + buffer.getSample (1, n)));
                        leftLevel += std::abs (buffer.getSample (0, n));
                    }
                }
                expectGreaterThan (monoLevel, 0.4 * leftLevel, modeName + ": the delayed sound in mono");
            }
        }

        beginTest ("Mode I+II: both sides sweep together, so the sound stays mono");
        {
            Chorus chorus;
            chorus.setParameters (0.8f, 0.5f, 0.5f);
            chorus.setMode (ChorusMode::oneAndTwo);
            chorus.prepare (testSampleRate, testBlockSize);

            int differing = 0;
            for (int block = 0; block < 50; ++block)
            {
                juce::AudioBuffer<float> buffer (2, testBlockSize);
                fillMono (buffer, sineAt, block * testBlockSize);
                chorus.process (buffer);
                for (int n = 0; n < testBlockSize; ++n)
                    if (! juce::exactlyEqual (buffer.getSample (0, n), buffer.getSample (1, n)))
                        ++differing;
            }
            expectEquals (differing, 0, "samples where left and right differ");
        }

        beginTest ("Modes I, II, I+II: the delayed copy is duller than Classic's");
        {
            for (int mode : { (int) ChorusMode::one, (int) ChorusMode::oneAndTwo })
            {
                const double lows  = wetLevel (mode, 500.0)   / wetLevel (ChorusMode::classic, 500.0);
                const double highs = wetLevel (mode, 12000.0) / wetLevel (ChorusMode::classic, 12000.0);
                expectWithinAbsoluteError (lows, 1.0, 0.05, ChorusMode::names[mode] + ": level at 500 Hz");
                expect (highs < 0.6, ChorusMode::names[mode] + ": level at 12 kHz is " + juce::String (highs, 2) + " of Classic's");
            }
        }

        beginTest ("Modes I, II, I+II: a loud input (a held chord before Gain) comes through without distortion");
        {
            for (int mode : { (int) ChorusMode::one, (int) ChorusMode::two, (int) ChorusMode::oneAndTwo })
            {
                Chorus chorus;
                chorus.setParameters (0.8f, 0.5f, 1.0f);   // only the delayed copy
                chorus.setMode (mode);
                chorus.prepare (testSampleRate, testBlockSize);

                // A 110 Hz sine at 4 times full scale; the delayed copy's 3rd harmonic shows any clipping
                Recording left;
                for (int block = 0; block < 100; ++block)
                {
                    juce::AudioBuffer<float> buffer (2, testBlockSize);
                    fillMono (buffer, [] (int n) { return 4.0f * (float) std::sin (juce::MathConstants<double>::twoPi * 110.0 * n / testSampleRate); },
                              block * testBlockSize);
                    chorus.process (buffer);
                    left.samples.insert (left.samples.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + testBlockSize);
                }

                // The sweep moves the pitch slightly: measure over 0.1 s windows and keep the worst
                double worst = 0.0;
                for (int begin = seconds (0.2); begin + seconds (0.1) < (int) left.samples.size(); begin += seconds (0.1))
                {
                    const int end = begin + seconds (0.1);
                    worst = juce::jmax (worst, windowedLevel (left.samples, begin, end, 330.0) / windowedLevel (left.samples, begin, end, 110.0));
                }
                expect (worst < 0.01, ChorusMode::names[mode] + ": 3rd harmonic at " + juce::String (worst * 100.0, 2) + " % of the fundamental");
            }
        }

        beginTest ("Switching modes while playing doesn't click");
        {
            Chorus chorus;
            chorus.setParameters (0.8f, 0.5f, 0.5f);
            chorus.prepare (testSampleRate, testBlockSize);

            // The largest step from one sample to the next, steady in each mode and around each switch
            double steadyStep = 0.0, switchStep = 0.0;
            float last[2] = { 0.0f, 0.0f };
            const int order[] = { ChorusMode::classic, ChorusMode::one, ChorusMode::two, ChorusMode::oneAndTwo,
                                  ChorusMode::classic, ChorusMode::oneAndTwo, ChorusMode::one, ChorusMode::classic };
            int block = 0;
            for (int mode : order)
            {
                chorus.setMode (mode);
                for (int b = 0; b < 40; ++b, ++block)
                {
                    juce::AudioBuffer<float> buffer (2, testBlockSize);
                    fillMono (buffer, sineAt, block * testBlockSize);
                    chorus.process (buffer);

                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < testBlockSize; ++i)
                        {
                            const double step = std::abs (buffer.getSample (ch, i) - last[ch]);
                            last[ch] = buffer.getSample (ch, i);
                            if (block == 0 && i == 0)
                                continue;
                            (b < 4 ? switchStep : steadyStep) = juce::jmax (b < 4 ? switchStep : steadyStep, step);
                        }
                }
            }
            expect (switchStep <= steadyStep * 1.2, "step at a switch " + juce::String (switchStep, 4)
                                                    + ", steady " + juce::String (steadyStep, 4));
        }

        beginTest ("Modes I, II, I+II: bounded, and silent within the tail length");
        {
            for (int mode : { (int) ChorusMode::one, (int) ChorusMode::two, (int) ChorusMode::oneAndTwo })
            {
                Chorus chorus;
                chorus.setParameters (0.8f, 0.5f, 1.0f);
                chorus.setMode (mode);
                chorus.prepare (testSampleRate, testBlockSize);

                float peak = 0.0f;
                juce::AudioBuffer<float> buffer (2, testBlockSize);
                for (int block = 0; block < 50; ++block)
                {
                    fillMono (buffer, sineAt, block * testBlockSize);
                    chorus.process (buffer);
                    peak = juce::jmax (peak, buffer.getMagnitude (0, testBlockSize));
                }
                expect (std::isfinite (peak) && peak <= 1.2f, ChorusMode::names[mode] + ": peak " + juce::String (peak));

                // The bucket-brigade filter rings on below any audible level: allow 1e-6 after the longest delay
                const int tail = (int) std::ceil (Chorus::maxDelaySeconds * testSampleRate) + 4;
                juce::AudioBuffer<float> silence (2, tail + testBlockSize);
                silence.clear();
                chorus.process (silence);
                float after = 0.0f;
                for (int ch = 0; ch < 2; ++ch)
                    after = juce::jmax (after, silence.getMagnitude (ch, tail, testBlockSize));
                expect (after < 1.0e-6f, ChorusMode::names[mode] + ": still sounding at " + juce::String (after));
            }
        }

        beginTest ("In the synth: Chorus Mix makes a note stereo, Mix 0 keeps it mono");
        {
            expect (juce::exactlyEqual (stereoDifference (0.0f), 0.0), "Mix 0 should give identical left and right");
            expect (stereoDifference (0.5f) > 0.01, "Mix 0.5 should make left and right differ");
            expect (juce::exactlyEqual (stereoDifference (0.0f, ChorusMode::one), 0.0), "I, Mix 0 should give identical left and right");
            expect (stereoDifference (0.5f, ChorusMode::one) > 0.01, "I, Mix 0.5 should make left and right differ");
        }
    }

private:
    // Plays one note through the whole processor and returns how much left and right differ
    static double stereoDifference (float chorusMix, int mode = ChorusMode::classic)
    {
        NorthlightProcessor processor;
        setValue (processor, ParamID::chorusMix, chorusMix);
        setValue (processor, ParamID::chorusMode, (float) mode);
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
