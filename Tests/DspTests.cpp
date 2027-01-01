#include "DSP/Oscillator.h"
#include "DSP/Lfo.h"

namespace
{
    constexpr double testSampleRate = 48000.0;

    // Upward zero crossings: one per cycle for every waveform here
    int countUpwardCrossings (const std::vector<double>& samples)
    {
        int count = 0;
        for (size_t i = 1; i < samples.size(); ++i)
            if (samples[i - 1] < 0.0 && samples[i] >= 0.0)
                ++count;
        return count;
    }

    double mean (const std::vector<double>& samples)
    {
        double sum = 0.0;
        for (auto v : samples)
            sum += v;
        return sum / (double) samples.size();
    }

    std::vector<double> renderOscillator (int shape, double frequency, int numSamples, double pulseWidth = 0.5)
    {
        Oscillator osc;
        osc.setNoiseSeed (1);   // the same noise in every run: its average would now and then end up past a limit by chance
        const double increment = frequency / testSampleRate;
        std::vector<double> out;
        out.reserve ((size_t) numSamples);

        for (int i = 0; i < numSamples; ++i)
        {
            out.push_back (osc.getSample (shape, increment, pulseWidth));
            osc.advance (increment);
        }

        return out;
    }
}

//==============================================================================
class OscillatorTests : public juce::UnitTest
{
public:
    OscillatorTests() : juce::UnitTest ("Oscillator", "DSP") {}

    void runTest() override
    {
        const int oneSecond = (int) testSampleRate;

        beginTest ("Every waveform stays in range, also at very high notes");
        for (int shape = 0; shape < Waveform::count; ++shape)
        {
            for (const double frequency : { 55.0, 440.0, 4186.0, 15000.0 })
            {
                for (const double width : { 0.05, 0.5, 0.95 })
                {
                    const auto out = renderOscillator (shape, frequency, oneSecond, width);
                    double peak = 0.0;
                    for (auto v : out)
                        peak = std::isfinite (v) ? juce::jmax (peak, std::abs (v)) : 1.0e9;

                    // Pulse is shifted to stay centred on 0, so a narrow pulse reaches up to 2 - 2 * width
                    const double limit = shape == Waveform::pulse ? 2.0 : 1.05;
                    expect (peak <= limit, Waveform::names[shape] + " at " + juce::String (frequency) + " Hz, width "
                                               + juce::String (width) + ": peak " + juce::String (peak));
                }
            }
        }

        beginTest ("Pitched waveforms play the right frequency");
        for (int shape = 0; shape < Waveform::count; ++shape)
        {
            if (shape == Waveform::noise)
                continue;

            const int cycles = countUpwardCrossings (renderOscillator (shape, 440.0, oneSecond, 0.3));
            expect (std::abs (cycles - 440) <= 1, Waveform::names[shape] + ": " + juce::String (cycles) + " cycles in 1 s, expected 440");
        }

        // 480 Hz = exactly 100 samples per cycle, so one second holds whole cycles only
        beginTest ("No DC offset: the waveforms are centred on 0");
        for (int shape = 0; shape < Waveform::count; ++shape)
        {
            for (const double width : { 0.1, 0.25, 0.5 })
            {
                const auto m = mean (renderOscillator (shape, 480.0, oneSecond, width));
                expect (std::abs (m) < 0.01, Waveform::names[shape] + ", width " + juce::String (width) + ": average " + juce::String (m));
            }
        }

        beginTest ("Pulse width sets how long each cycle stays high");
        for (const double width : { 0.1, 0.25, 0.5, 0.75 })
        {
            const auto out = renderOscillator (Waveform::pulse, 480.0, oneSecond, width);
            const auto high = std::count_if (out.begin(), out.end(), [] (double v) { return v > 0.0; });
            const double fraction = (double) high / (double) out.size();
            expectWithinAbsoluteError (fraction, width, 0.02, "width " + juce::String (width));
        }

        beginTest ("After reset, sine and triangle start at 0 going up");
        for (const int shape : { (int) Waveform::sine, (int) Waveform::triangle })
        {
            const auto out = renderOscillator (shape, 100.0, 10);
            expectWithinAbsoluteError (out[0], 0.0, 1.0e-3, Waveform::names[shape] + ": first sample");
            expect (out[5] > out[0], Waveform::names[shape] + " should be rising");
        }
    }
};

static OscillatorTests oscillatorTests;

//==============================================================================
class LfoTests : public juce::UnitTest
{
public:
    LfoTests() : juce::UnitTest ("LFO", "DSP") {}

    void runTest() override
    {
        beginTest ("Every shape stays within -1..+1");
        for (int shape = 0; shape < LfoShape::count; ++shape)
        {
            const auto out = render (shape, 5.0, 2.0);
            double peak = 0.0;
            for (auto v : out)
                peak = std::isfinite (v) ? juce::jmax (peak, std::abs (v)) : 1.0e9;

            expect (peak <= 1.0, LfoShape::names[shape] + ": peak " + juce::String (peak));
        }

        beginTest ("Rate sets the speed");
        for (const int shape : { (int) LfoShape::sine, (int) LfoShape::triangle, (int) LfoShape::square })
        {
            // 10 Hz for 1 s: the crossings at 0.1 .. 0.9 s, and maybe the one at exactly 1 s
            const int cycles = countUpwardCrossings (render (shape, 10.0, 1.0));
            expect (cycles == 9 || cycles == 10, LfoShape::names[shape] + ": " + juce::String (cycles) + " cycles at 10 Hz");
        }

        beginTest ("After reset, sine and triangle start at 0 going up");
        for (const int shape : { (int) LfoShape::sine, (int) LfoShape::triangle })
        {
            const auto out = render (shape, 2.0, 0.05);
            expectWithinAbsoluteError (out[0], 0.0, 1.0e-3, LfoShape::names[shape] + ": first value");
            expect (out[1000] > 0.1, LfoShape::names[shape] + " should be rising");
        }

        beginTest ("Square reaches both extremes (smoothing doesn't round it off)");
        {
            const auto out = render (LfoShape::square, 2.0, 2.0);
            expect (*std::max_element (out.begin(), out.end()) > 0.99);
            expect (*std::min_element (out.begin(), out.end()) < -0.99);
        }

        beginTest ("Saw Up rises through the cycle; Saw Down is its mirror image: starts at the top and falls");
        {
            const auto up = render (LfoShape::saw, 2.0, 1.0), down = render (LfoShape::sawDown, 2.0, 1.0);
            double largestDifference = 0.0;
            for (size_t i = 0; i < up.size(); ++i)
                largestDifference = juce::jmax (largestDifference, std::abs (up[i] + down[i]));
            expectLessThan (largestDifference, 1.0e-9, "mirror image");

            const auto at = [&down] (double seconds) { return down[(size_t) (seconds * testSampleRate)]; };
            expectGreaterThan (down[0], 0.99, "the first beat hits at once");
            expectWithinAbsoluteError (at (0.25), 0.0, 0.05, "halfway down in the middle of the cycle");
            expectLessThan (at (0.49), -0.9, "at the bottom before the next beat");
            expectGreaterThan (at (0.53), 0.8, "back at the top 30 ms into the next beat");
        }

        beginTest ("Random picks a new value every cycle");
        {
            const auto out = render (LfoShape::randomSteps, 10.0, 1.0);
            juce::SortedSet<int> steps;   // values at the middle of each cycle, rounded
            for (int cycle = 0; cycle < 10; ++cycle)
                steps.add (juce::roundToInt (out[(size_t) ((cycle + 0.5) * testSampleRate / 10.0)] * 1000.0));

            expect (steps.size() >= 8, juce::String (steps.size()) + " different values in 10 cycles");
        }
    }

private:
    static std::vector<double> render (int shape, double rate, double seconds)
    {
        Lfo lfo;
        lfo.prepare (testSampleRate);
        lfo.setShape (shape);
        lfo.reset();

        std::vector<double> out;
        for (int i = 0; i < (int) (seconds * testSampleRate); ++i)
            out.push_back (lfo.getNextSample (rate / testSampleRate));

        return out;
    }
};

static LfoTests lfoTests;
