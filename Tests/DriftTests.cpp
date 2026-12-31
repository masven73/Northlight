#include "DSP/Drift.h"
#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    double centsFrom (double hz, double reference) { return 1200.0 * std::log2 (hz / reference); }

    struct DriftSettings
    {
        float drift = 1.0f;
        float mix   = 0.0f;   // Osc 2
        float sub   = 0.0f;
    };

    // A clean sine that holds its level: its pitch can be measured
    void apply (NorthlightProcessor& processor, DriftSettings s)
    {
        setValue (processor, ParamID::wave, (float) Waveform::sine);
        setValue (processor, ParamID::osc2Wave, (float) Waveform::sine);
        setValue (processor, ParamID::osc2Detune, 0.0f);
        setValue (processor, ParamID::osc2Mix, s.mix);
        setValue (processor, ParamID::subWave, (float) SubWave::sine);
        setValue (processor, ParamID::subMix, s.sub);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::release, 0.01f);
        setValue (processor, ParamID::voiceDrift, s.drift);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    // The pitch in cents from A4, measured every quarter of a second
    std::vector<double> getPitches (const Recording& rec, int start, double duration)
    {
        std::vector<double> pitches;
        for (double t = 0.05; t + 0.25 <= duration; t += 0.25)
            pitches.push_back (centsFrom (rec.frequency (start, t, t + 0.25), 440.0));
        return pitches;
    }

    double getRange (const std::vector<double>& values)
    {
        const auto [low, high] = std::minmax_element (values.begin(), values.end());
        return *high - *low;
    }
}

//==============================================================================
class DriftTests : public juce::UnitTest
{
public:
    DriftTests() : juce::UnitTest ("Drift", "DSP") {}

    void runTest() override
    {
        beginTest ("Drift stays within -1..+1, uses most of it, and moves slowly without jumps");
        {
            for (int seed = 0; seed < 20; ++seed)
            {
                Drift drift;
                drift.reset (seed * 1000003);

                float low = 1.0f, high = -1.0f, largestStep = 0.0f, last = drift.getValue();
                for (int i = 0; i < 12000; ++i)   // two minutes in steps of 10 ms
                {
                    drift.advance (0.01);
                    const float value = drift.getValue();
                    largestStep = juce::jmax (largestStep, std::abs (value - last));
                    low  = juce::jmin (low, value);
                    high = juce::jmax (high, value);
                    last = value;
                }

                expect (low >= -1.0f && high <= 1.0f);
                expect (low < -0.6f && high > 0.6f, "wanders both ways");
                expectLessThan (largestStep, 0.022f);   // the whole way, -1 to +1, takes at least 1.5 seconds
            }
        }

        beginTest ("The same movement with any block size");
        {
            Drift small, large;
            small.reset (4711);
            large.reset (4711);
            for (int block = 0; block < 200; ++block)
            {
                for (int i = 0; i < 64; ++i)
                    small.advance (32.0 / testSampleRate);
                large.advance (2048.0 / testSampleRate);
                expectWithinAbsoluteError (small.getValue(), large.getValue(), 1.0e-4f);
            }
        }

        beginTest ("Off by default; 0 % is exactly in tune");
        {
            NorthlightProcessor processor;
            expectEquals (getValue (processor, ParamID::voiceDrift), 0.0f);

            apply (processor, { 0.0f });
            Recorder rec { processor };
            const int start = rec.play (3.0, noteOns ({ 69 }));
            for (const double pitch : getPitches (rec, start, 3.0))
                expectWithinAbsoluteError (pitch, 0.0, 0.05);
        }

        beginTest ("100 %: a held note wanders, never more than 10 cents, and less at 30 %");
        {
            NorthlightProcessor a, b;
            apply (a, { 1.0f });
            apply (b, { 0.3f });
            Recorder full { a }, less { b };
            const auto fullPitches = getPitches (full, full.play (20.0, noteOns ({ 69 })), 20.0);
            const auto lessPitches = getPitches (less, less.play (20.0, noteOns ({ 69 })), 20.0);

            for (size_t i = 0; i < fullPitches.size(); ++i)
            {
                expectLessThan (std::abs (fullPitches[i]), 10.1);
                expectWithinAbsoluteError (lessPitches[i], 0.3 * fullPitches[i], 0.1);
            }
            expectGreaterThan (getRange (fullPitches), 5.0);
        }

        beginTest ("It goes on between notes: the same key is not at the same pitch each time");
        {
            NorthlightProcessor processor;
            apply (processor, {});
            setValue (processor, ParamID::voiceMode, (float) VoiceMode::mono);   // always the same voice
            Recorder rec { processor };

            std::vector<double> pitches;
            for (int i = 0; i < 6; ++i)
            {
                const int start = rec.play (0.4, noteOns ({ 69 }));
                pitches.push_back (centsFrom (rec.frequency (start, 0.05, 0.4), 440.0));
                rec.play (2.0, noteOffs ({ 69 }));
            }
            expectGreaterThan (getRange (pitches), 2.0);
        }

        beginTest ("Osc 1 and Osc 2 drift apart, and so do the voices: tones in unison beat");
        {
            NorthlightProcessor a, b;
            apply (a, { 1.0f, 0.0f });
            apply (b, { 1.0f, 1.0f });   // the same voice, but only Osc 2 is heard
            Recorder osc1 { a }, osc2 { b };
            const auto pitches1 = getPitches (osc1, osc1.play (10.0, noteOns ({ 69 })), 10.0);
            const auto pitches2 = getPitches (osc2, osc2.play (10.0, noteOns ({ 69 })), 10.0);

            double largest = 0.0;
            for (size_t i = 0; i < pitches1.size(); ++i)
                largest = juce::jmax (largest, std::abs (pitches1[i] - pitches2[i]));
            expectGreaterThan (largest, 2.0);

            // Poly: a second voice, an octave up, measured by itself
            NorthlightProcessor c;
            apply (c, {});
            Recorder second { c };
            second.play (0.1, noteOns ({ 40 }));   // takes the first voice
            const int start = second.play (0.1, noteOns ({ 69 }));
            second.play (10.0, noteOffs ({ 40 }));
            const auto pitchesOther = getPitches (second, start + seconds (0.15), 9.5);

            largest = 0.0;
            for (size_t i = 0; i < pitchesOther.size(); ++i)
                largest = juce::jmax (largest, std::abs (pitches1[i] - pitchesOther[i]));
            expectGreaterThan (largest, 2.0);
        }

        beginTest ("The sub-oscillator follows Osc 1: exactly an octave below, all the time");
        {
            // Two sines locked an octave apart repeat exactly: their sum keeps its peak level. Drifting apart, it would beat.
            NorthlightProcessor processor;
            apply (processor, { 1.0f, 0.0f, 1.0f });
            Recorder rec { processor };
            const int start = rec.play (10.0, noteOns ({ 69 }));

            const auto peakIn = [&rec, start] (double from, double to)
            {
                float peak = 0.0f;
                const auto [begin, end] = rec.range (start, from, to);
                for (int i = begin; i < end; ++i)
                    peak = juce::jmax (peak, rec.samples[(size_t) i]);
                return peak;
            };

            const float first = peakIn (0.1, 0.3);
            for (double t = 1.0; t < 9.7; t += 0.5)
                expectWithinAbsoluteError (peakIn (t, t + 0.2) / first, 1.0f, 0.01f);
        }

        beginTest ("Reproducible: the same every time playback is set up");
        {
            NorthlightProcessor a;
            apply (a, { 1.0f, 0.5f });
            Recorder first { a };
            first.play (2.0, noteOns ({ 69 }));
            first.play (0.5, noteOffs ({ 69 }));   // silent again before the second time

            a.prepareToPlay (testSampleRate, testBlockSize);
            Recorder second { a };
            second.play (2.0, noteOns ({ 69 }));

            // Not bit for bit: Apple Silicon can round the last bit differently from one run to the next (3e-8 measured).
            // Drift moving in any other way gives differences many thousand times larger than this limit (-140 dB).
            const float limit = 1.0e-7f;
            float largest = 0.0f;
            int firstDifferent = -1, numDifferent = 0;
            for (size_t i = 0; i < second.samples.size(); ++i)
            {
                const float difference = std::abs (second.samples[i] - first.samples[i]);
                largest = juce::jmax (largest, difference);
                if (difference > limit && numDifferent++ == 0)
                    firstDifferent = (int) i;
            }

            expect (numDifferent == 0, juce::String (numDifferent) + " samples differ, the first at " + juce::String (firstDifferent)
                                         + ", by at most " + juce::String (largest, 10));
        }

        beginTest ("No clicks: while drifting, or when the knob jumps");
        {
            NorthlightProcessor processor;
            apply (processor, { 0.0f });
            Recorder rec { processor };
            rec.play (0.5, noteOns ({ 69 }));
            const float steady = rec.largestStep (0, 0.1, 0.5);

            setValue (processor, ParamID::voiceDrift, 1.0f);
            const int start = rec.play (6.0);
            expectLessThan (rec.largestStep (start, 0.0, 6.0), steady * 1.02f);
        }
    }
};

static DriftTests driftTests;
