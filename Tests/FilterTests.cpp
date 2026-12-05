#include "TestHelpers.h"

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
    };

    // Plays one held note and returns the recording (from 0.1 s on, the attack is over)
    Recording playNote (const Settings& s, int note, juce::uint8 velocity = 127)
    {
        NorthlightProcessor processor;
        setValue (processor, ParamID::wave, (float) s.wave);
        setValue (processor, ParamID::filterType, (float) s.type);
        setValue (processor, ParamID::cutoff, s.cutoff);
        setValue (processor, ParamID::resonance, 0.707f);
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
    }
};

static FilterTests filterTests;
