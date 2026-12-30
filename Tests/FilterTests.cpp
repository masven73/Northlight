#include "TestHelpers.h"
#include "Presets/FactoryPresets.h"

using namespace TestHelpers;

namespace
{
    constexpr int a2 = 45, a3 = 57;   // 110 Hz and 220 Hz

    struct Settings
    {
        int   type     = FilterType::lowPass;
        float cutoff   = 1000.0f;
        float drive    = 0.0f;
        float velocity = 0.0f;   // the Velocity knob
        int   wave     = Waveform::saw;
        int   slope    = FilterSlope::db12;
        float resonance = 0.707f;
    };

    // Plays one held note and returns the recording (from 0.1 s on, the attack is over)
    Recording playNote (const Settings& s, int note, juce::uint8 velocity = 127)
    {
        NorthlightProcessor processor;
        setValue (processor, ParamID::wave, (float) s.wave);
        setValue (processor, ParamID::filterType, (float) s.type);
        setValue (processor, ParamID::cutoff, s.cutoff);
        setValue (processor, ParamID::filterSlope, (float) s.slope);
        setValue (processor, ParamID::resonance, s.resonance);
        setValue (processor, ParamID::filterDrive, s.drive);
        setValue (processor, ParamID::filterVelocity, s.velocity);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        processor.prepareToPlay (testSampleRate, testBlockSize);

        Recorder rec { processor };
        rec.play (0.5, noteOns ({ note }, velocity));
        return rec;
    }

    // Level of one frequency in a recording, measured from 0.1 to 0.5 s
    double level (const Recording& recording, double hz)
    {
        return recording.toneLevel (0, 0.1, 0.5, hz);
    }
}

//==============================================================================
class FilterTests : public juce::UnitTest
{
public:
    FilterTests() : juce::UnitTest ("Filter type, drive and velocity", "Voice") {}

    void runTest() override
    {
        beginTest ("The new filter settings default to the 1.0.0 filter: low-pass, no drive, no velocity");
        {
            NorthlightProcessor processor;
            expectEquals ((int) getValue (processor, ParamID::filterType), (int) FilterType::lowPass);
            expectEquals (getValue (processor, ParamID::filterDrive), 0.0f);
            expectEquals (getValue (processor, ParamID::filterVelocity), 0.0f);
        }

        // A 110 Hz saw has every harmonic: the filter types keep different ones
        const auto lowPass  = playNote ({ FilterType::lowPass,  1000.0f }, a2);
        const auto highPass = playNote ({ FilterType::highPass, 1000.0f }, a2);
        const auto bandPass = playNote ({ FilterType::bandPass, 1000.0f }, a2);
        const double fundamental = 110.0, nearCutoff = 990.0, high = 7040.0;

        beginTest ("Low-pass keeps the lows and removes the highs");
        expect (level (lowPass, fundamental) > 10.0 * level (lowPass, high));

        beginTest ("High-pass removes the lows and keeps the highs");
        expect (level (highPass, fundamental) < 0.1 * level (lowPass, fundamental), "the fundamental should be gone");
        expect (level (highPass, high) > 5.0 * level (lowPass, high), "the highs should pass");

        beginTest ("Band-pass keeps only what is near the cutoff");
        expect (level (bandPass, fundamental) < 0.3 * level (lowPass, fundamental), "too much low end");
        expect (level (bandPass, high) < 0.3 * level (highPass, high), "too much high end");
        expect (level (bandPass, nearCutoff) > 0.5 * level (lowPass, nearCutoff), "the band around the cutoff should pass");

        // Drive, heard on a clean sine through an open filter
        const Settings sine { FilterType::lowPass, 20000.0f, 0.0f, 0.0f, Waveform::sine };
        auto withDrive = [sine] (float drive) { auto s = sine; s.drive = drive; return s; };

        beginTest ("Drive adds harmonics (saturation)");
        {
            const auto clean  = playNote (sine, a3);
            const auto driven = playNote (withDrive (1.0f), a3);
            expect (level (clean, 660.0) < 0.001 * level (clean, 220.0), "a clean sine has no 3rd harmonic");
            expect (level (driven, 660.0) > 0.05 * level (driven, 220.0), "drive should add a 3rd harmonic");
        }

        beginTest ("Drive fades in from a clean signal (no jump when it leaves 0)");
        {
            const auto clean  = playNote (sine, a3);
            const auto little = playNote (withDrive (0.01f), a3);
            float peak = 0.0f, difference = 0.0f;
            for (size_t i = 0; i < clean.samples.size(); ++i)
            {
                peak       = juce::jmax (peak, std::abs (clean.samples[i]));
                difference = juce::jmax (difference, std::abs (clean.samples[i] - little.samples[i]));
            }
            expect (difference < 0.01f * peak, "1 % drive changed the sound by " + juce::String (100.0f * difference / peak, 1) + " %");
        }

        beginTest ("Drive leaves no constant offset, also with a narrow pulse");
        {
            for (const float width : { 0.1f, 0.3f, 0.5f })
            {
                NorthlightProcessor processor;
                setValue (processor, ParamID::wave,        (float) Waveform::pulse);
                setValue (processor, ParamID::pulseWidth,  width);
                setValue (processor, ParamID::filterDrive, 0.5f);
                setValue (processor, ParamID::sustain,     1.0f);
                processor.prepareToPlay (testSampleRate, testBlockSize);

                Recorder rec { processor };
                rec.play (1.5, noteOns ({ 57 }));

                double mean = 0.0;
                for (int i = seconds (0.5); i < seconds (1.5); ++i)
                    mean += rec.samples[(size_t) i];
                expectLessThan (std::abs (mean / seconds (1.0)), 0.002, "width " + juce::String (width));
            }
        }

        beginTest ("Drive never pushes a note above full level");
        {
            const auto driven = playNote (withDrive (1.0f), a3);
            float peak = 0.0f;
            for (auto v : driven.samples)
                peak = juce::jmax (peak, std::abs (v));

            const float outputGain = juce::Decibels::decibelsToGain (-12.0f);   // the Gain knob's default
            expect (peak <= outputGain * 1.01f, "peak " + juce::String (peak / outputGain, 3) + " of full level");
        }

        // Velocity: the brightness (a high harmonic against the fundamental) of a soft and a hard note
        auto brightness = [] (float velocityKnob, juce::uint8 noteVelocity)
        {
            const auto rec = playNote ({ FilterType::lowPass, 1000.0f, 0.0f, velocityKnob }, a2, noteVelocity);
            return level (rec, 1760.0) / level (rec, 110.0);
        };

        beginTest ("Velocity 0 %: soft and hard notes are equally bright");
        expectWithinAbsoluteError (brightness (0.0f, 32) / brightness (0.0f, 127), 1.0, 0.01);

        beginTest ("Velocity 100 %: soft notes are darker");
        expect (brightness (1.0f, 32) < 0.2 * brightness (1.0f, 127));

        beginTest ("Velocity: the hardest note plays at the Cutoff knob's value");
        expectWithinAbsoluteError (brightness (1.0f, 127) / brightness (0.0f, 127), 1.0, 0.01);

        testSlope();
    }

private:
    // 24 dB slope: a second filter stage. The same saw through each type at 12 and 24 dB.
    void testSlope()
    {
        auto play = [] (int type, float cutoff, int slope, float resonance = 0.707f)
        {
            Settings s { type, cutoff };
            s.slope     = slope;
            s.resonance = resonance;
            return playNote (s, a2);
        };

        beginTest ("Slope defaults to 12 dB, the filter as before");
        {
            NorthlightProcessor processor;
            expectEquals ((int) getValue (processor, ParamID::filterSlope), (int) FilterSlope::db12);
        }

        beginTest ("24 dB low-pass: twice as steep above the cutoff, the lows unchanged");
        {
            const auto db12 = play (FilterType::lowPass, 1000.0f, FilterSlope::db12);
            const auto db24 = play (FilterType::lowPass, 1000.0f, FilterSlope::db24);
            // 3960 Hz is about 2 octaves above the cutoff: 12 dB further down at 12 dB, 24 dB further at 24 dB
            const double extraCut = juce::Decibels::gainToDecibels (level (db24, 3960.0) / level (db12, 3960.0));
            expectLessThan (extraCut, -18.0, "extra cut at 2 octaves above the cutoff (dB)");
            expectWithinAbsoluteError (level (db24, 110.0) / level (db12, 110.0), 1.0, 0.05, "fundamental");
        }

        beginTest ("24 dB high-pass: twice as steep below the cutoff, the highs unchanged");
        {
            const auto db12 = play (FilterType::highPass, 2000.0f, FilterSlope::db12);
            const auto db24 = play (FilterType::highPass, 2000.0f, FilterSlope::db24);
            const double extraCut = juce::Decibels::gainToDecibels (level (db24, 440.0) / level (db12, 440.0));
            expectLessThan (extraCut, -18.0, "extra cut at 2 octaves below the cutoff (dB)");
            expectWithinAbsoluteError (level (db24, 7920.0) / level (db12, 7920.0), 1.0, 0.05, "2 octaves above the cutoff");
        }

        beginTest ("24 dB band-pass: narrower, same level at the cutoff");
        {
            const auto db12 = play (FilterType::bandPass, 880.0f, FilterSlope::db12);
            const auto db24 = play (FilterType::bandPass, 880.0f, FilterSlope::db24);
            expectWithinAbsoluteError (level (db24, 880.0) / level (db12, 880.0), 1.0, 0.1, "at the cutoff");
            expectLessThan (level (db24, 110.0) / level (db12, 110.0), 0.5, "3 octaves below");
            expectLessThan (level (db24, 7040.0) / level (db12, 7040.0), 0.5, "3 octaves above");
        }

        beginTest ("24 dB with full resonance: the peak stays about the same as at 12 dB, no runaway");
        {
            for (int type : { (int) FilterType::lowPass, (int) FilterType::highPass, (int) FilterType::bandPass })
            {
                const auto db12 = play (type, 1000.0f, FilterSlope::db12, 5.0f);
                const auto db24 = play (type, 1000.0f, FilterSlope::db24, 5.0f);
                const float peak12 = db12.peak (0, 0.0, 0.5), peak24 = db24.peak (0, 0.0, 0.5);
                const bool finite = std::all_of (db24.samples.begin(), db24.samples.end(), [] (float v) { return std::isfinite (v); });
                expect (finite, FilterType::names[type] + ": not finite");
                expectLessThan (peak24, 1.2f * peak12, FilterType::names[type] + ": peak against 12 dB");
                expectWithinAbsoluteError (db24.peak (0, 0.4, 0.5) / db24.peak (0, 0.2, 0.3), 1.0f, 0.1f,
                                           FilterType::names[type] + ": level should hold steady");
            }
        }

        beginTest ("Switching Slope while a note plays doesn't click");
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::wave, Waveform::sine);   // a smooth wave: any jump is a click
            setValue (processor, ParamID::cutoff, 300.0f);
            setValue (processor, ParamID::attack, 0.002f);
            setValue (processor, ParamID::sustain, 1.0f);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            const auto start = rec.play (0.3, noteOns ({ a3 }));
            const float normalStep = rec.largestStep (start, 0.1, 0.3);

            setValue (processor, ParamID::filterSlope, FilterSlope::db24);
            const auto afterSwitch = rec.play (0.1);
            setValue (processor, ParamID::filterSlope, FilterSlope::db12);
            const auto afterSwitchBack = rec.play (0.1);

            expectLessThan (rec.largestStep (afterSwitch, 0.0, 0.1),     1.5f * normalStep, "to 24 dB");
            expectLessThan (rec.largestStep (afterSwitchBack, 0.0, 0.1), 1.5f * normalStep, "back to 12 dB");
        }

        beginTest ("Resonance knob: 0 % is flat (Q 0.707, the default), 100 % is Q 5, always rising");
        {
            NorthlightProcessor processor;
            auto& param = getParameter (processor, ParamID::resonance);
            expectWithinAbsoluteError (param.convertFrom0to1 (0.0f), 0.707f, 1.0e-6f, "bottom");
            expectWithinAbsoluteError (param.convertFrom0to1 (1.0f), 5.0f, 1.0e-5f, "top");
            expectEquals (param.getValue(), 0.0f, "the default is the bottom");
            expectEquals (param.getCurrentValueAsText(), juce::String ("0 %"));
            expectEquals (param.getText (1.0f, 10), juce::String ("100 %"));
            expectWithinAbsoluteError (param.getValueForText ("50 %"), 0.5f, 1.0e-6f, "typed in");

            float previous = 0.0f;
            bool rising = true;
            for (int i = 0; i <= 1000; ++i)
            {
                const auto q = param.convertFrom0to1 ((float) i / 1000.0f);
                rising = rising && q > previous;
                previous = q;
            }
            expect (rising, "Q rises with the knob");
        }

        beginTest ("Resonance values load unchanged (every factory preset); values below 0.707 from 1.3.0 load as 0 %");
        {
            std::vector<float> values { 0.707f, 0.8445f, 1.2f, 3.8f, 5.0f };
            for (const auto& preset : getFactoryPresets())
                if (auto it = preset.values.find (ParamID::resonance); it != preset.values.end())
                    values.push_back (it->second);

            NorthlightProcessor processor;
            float worst = 0.0f;
            for (auto q : values)
            {
                expectGreaterOrEqual (q, 0.707f, "a factory preset below the knob's range");
                setValue (processor, ParamID::resonance, q);
                worst = juce::jmax (worst, std::abs (getValue (processor, ParamID::resonance) - q) / q);
            }
            expectLessThan (worst, 1.0e-5f, "largest relative change");

            setValue (processor, ParamID::resonance, 0.3f);
            expectWithinAbsoluteError (getValue (processor, ParamID::resonance), 0.707f, 1.0e-6f, "Q 0.3 from an old preset");
        }
    }
};

static FilterTests filterTests;
