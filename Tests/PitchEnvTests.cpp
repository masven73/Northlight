#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    constexpr int    note   = 57;      // A3
    constexpr double noteHz = 220.0;
}

//==============================================================================
// Pitch envelope: each (re)triggered note starts Amount semitones away and slides to its pitch,
// exponentially, reaching 1 % of Amount after the Decay time.
class PitchEnvTests : public juce::UnitTest
{
public:
    PitchEnvTests() : juce::UnitTest ("Pitch envelope", "Voice") {}

    void runTest() override
    {
        auto semitonesAbove = [] (double hz) { return 12.0 * std::log2 (hz / noteHz); };

        beginTest ("Off by default: Amount 0, and then Decay changes nothing");
        {
            NorthlightProcessor processor;
            expectEquals (getValue (processor, ParamID::pitchEnvAmount), 0.0f);

            auto render = [] (float decaySeconds)
            {
                NorthlightProcessor p;
                setUpSine (p);
                setValue (p, ParamID::pitchEnvDecay, decaySeconds);
                p.prepareToPlay (testSampleRate, testBlockSize);
                Recorder rec { p };
                rec.play (0.3, noteOns ({ note }));
                return rec.samples;
            };
            expect (render (0.01f) == render (2.0f), "Decay must not matter while Amount is 0");
        }

        beginTest ("Starts Amount above the note and arrives after the Decay time");
        {
            NorthlightProcessor processor;
            setUpSine (processor, 12.0f, 0.2f);
            Recorder rec { processor };
            const auto start = rec.play (0.5, noteOns ({ note }));

            // First 10 ms: still most of an octave up (the envelope is at 79 % after 10 ms)
            expectGreaterThan (semitonesAbove (rec.frequency (start, 0.0, 0.01)), 9.0);

            // Half the Decay time: 10 % of Amount left = 1.2 semitones
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.095, 0.105)), 1.2, 0.15);

            // After the Decay time: on the note
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.25, 0.45)), 0.0, 0.05);
        }

        beginTest ("A negative Amount starts below the note");
        {
            NorthlightProcessor processor;
            setUpSine (processor, -12.0f, 0.2f);
            Recorder rec { processor };
            const auto start = rec.play (0.5, noteOns ({ note }));
            expectLessThan (semitonesAbove (rec.frequency (start, 0.0, 0.01)), -9.0);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.25, 0.45)), 0.0, 0.05);
        }

        beginTest ("Legato: an overlapping note doesn't restart it; Mono does");
        {
            auto pitchJustAfterSecondNote = [&] (int voiceMode)
            {
                NorthlightProcessor processor;
                setUpSine (processor, 12.0f, 0.1f);
                setValue (processor, ParamID::voiceMode, (float) voiceMode);
                processor.prepareToPlay (testSampleRate, testBlockSize);
                Recorder rec { processor };
                rec.play (0.3, noteOns ({ note }));                   // first note: envelope done by now
                const auto second = rec.play (0.1, noteOns ({ note + 12 }));   // overlapping, an octave up
                return semitonesAbove (rec.frequency (second, 0.002, 0.012)) - 12.0;
            };

            expectWithinAbsoluteError (pitchJustAfterSecondNote (VoiceMode::legato), 0.0, 0.1);
            expectGreaterThan (pitchJustAfterSecondNote (VoiceMode::mono), 6.0);
        }

        beginTest ("Attack: starts on the note, reaches Amount after the Attack time, then falls back");
        {
            NorthlightProcessor processor;
            expectEquals (getValue (processor, ParamID::pitchEnvAttack), 0.0f);
            setUpSine (processor, 12.0f, 0.2f);
            setValue (processor, ParamID::pitchEnvAttack, 0.2f);
            Recorder rec { processor };
            const auto start = rec.play (0.8, noteOns ({ note }));

            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.0, 0.015)), 0.4, 0.3);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.09, 0.11)), 6.0, 0.3);
            expectGreaterThan (semitonesAbove (rec.frequency (start, 0.19, 0.205)), 10.5);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.295, 0.305)), 1.2, 0.2);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.5, 0.7)), 0.0, 0.05);
        }

        beginTest ("Target Osc 2: Osc 1 stays on the note, Osc 2 moves");
        {
            for (float mix : { 0.0f, 1.0f })
            {
                NorthlightProcessor processor;
                setUpSine (processor, 12.0f, 0.2f);
                setUpOsc2 (processor, mix);
                setValue (processor, ParamID::pitchEnvTarget, (float) PitchEnvTarget::osc2);
                Recorder rec { processor };
                const auto start = rec.play (0.5, noteOns ({ note }));
                const double early = semitonesAbove (rec.frequency (start, 0.0, 0.01));
                expect (mix > 0.0f ? early > 9.0 : std::abs (early) < 0.05, "Mix " + juce::String (mix) + ": " + juce::String (early) + " semitones");
                expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.25, 0.45)), 0.0, 0.05);
            }
        }

        beginTest ("LFO target Osc 2 Pitch: Osc 1 stays on the note, Osc 2 swings an octave up and down");
        {
            for (float mix : { 0.0f, 1.0f })
            {
                NorthlightProcessor processor;
                setUpSine (processor);
                setUpOsc2 (processor, mix);
                setValue (processor, ParamID::lfoTarget, (float) LfoTarget::osc2Pitch);
                setValue (processor, ParamID::lfoShape, (float) LfoShape::square);
                setValue (processor, ParamID::lfoRate, 1.0f);
                setValue (processor, ParamID::lfoDepth, 1.0f);
                Recorder rec { processor };
                const auto start = rec.play (1.0, noteOns ({ note }));
                expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.1, 0.45)), mix > 0.0f ? 12.0 : 0.0, 0.05);
                expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.6, 0.95)), mix > 0.0f ? -12.0 : 0.0, 0.05);
            }
        }

        // Osc 2 an octave up: FM adds a tone at three times the note, which a clean sine doesn't have
        auto fmLevel = [] (const Recorder& rec, int start, double from, double to)
        {
            return rec.toneLevel (start, from, to, 3.0 * noteHz) / rec.toneLevel (start, from, to, noteHz);
        };

        beginTest ("Target FM: moves the FM knob (up from 0, or down), then back; the pitch stays");
        {
            for (float amount : { 24.0f, -24.0f })
            {
                NorthlightProcessor processor;
                setUpSine (processor, amount, 0.3f);
                setUpOsc2 (processor, 0.0f);
                setValue (processor, ParamID::osc2Octave, 1.0f);
                setValue (processor, ParamID::osc2Fm, amount > 0.0f ? 0.0f : 0.5f);
                setValue (processor, ParamID::pitchEnvTarget, (float) PitchEnvTarget::fm);
                Recorder rec { processor };
                const auto start = rec.play (0.8, noteOns ({ note }));
                const double early = fmLevel (rec, start, 0.0, 0.02), late = fmLevel (rec, start, 0.5, 0.75);
                expect (amount > 0.0f ? early > 0.2 && late < 0.001 : late > 5.0 * early,
                        "Amount " + juce::String (amount) + ": early " + juce::String (early) + ", late " + juce::String (late));
            }
        }

        beginTest ("LFO target FM: up and down around the FM knob");
        {
            NorthlightProcessor processor;
            setUpSine (processor);
            setUpOsc2 (processor, 0.0f);
            setValue (processor, ParamID::osc2Octave, 1.0f);
            setValue (processor, ParamID::osc2Fm, 0.25f);
            setValue (processor, ParamID::lfoTarget, (float) LfoTarget::fm);
            setValue (processor, ParamID::lfoShape, (float) LfoShape::square);
            setValue (processor, ParamID::lfoRate, 1.0f);
            setValue (processor, ParamID::lfoDepth, 0.5f);   // +/- 25 %
            Recorder rec { processor };
            const auto start = rec.play (1.0, noteOns ({ note }));
            expectGreaterThan (fmLevel (rec, start, 0.1, 0.45), 0.3);
            expectLessThan (fmLevel (rec, start, 0.6, 0.95), 0.001);
        }

        beginTest ("FM from the envelope doesn't click when a Mono note retriggers it");
        {
            NorthlightProcessor processor;
            setUpSine (processor, 24.0f, 0.1f);
            setUpOsc2 (processor, 0.0f);
            setValue (processor, ParamID::pitchEnvTarget, (float) PitchEnvTarget::fm);
            setValue (processor, ParamID::voiceMode, (float) VoiceMode::mono);
            processor.prepareToPlay (testSampleRate, testBlockSize);
            Recorder rec { processor };
            const auto first  = rec.play (0.4, noteOns ({ note }));
            const auto second = rec.play (0.4, noteOns ({ note }));
            const float normal = rec.largestStep (first, 0.02, 0.2);   // FM's own steepest slope, after the start
            expectLessThan (rec.largestStep (second, -0.001, 0.05), normal * 2.0f);
        }
    }

private:
    // Osc 2 a plain sine too, exactly at the note
    static void setUpOsc2 (NorthlightProcessor& processor, float mix)
    {
        setValue (processor, ParamID::osc2Wave, (float) Waveform::sine);
        setValue (processor, ParamID::osc2Detune, 0.0f);
        setValue (processor, ParamID::osc2Mix, mix);
    }

    // A plain sine (no filtering, full sustain), with the given pitch envelope, prepared to play
    static void setUpSine (NorthlightProcessor& processor, float amount = 0.0f, float decaySeconds = 0.1f)
    {
        setValue (processor, ParamID::wave, Waveform::sine);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.001f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::pitchEnvAmount, amount);
        setValue (processor, ParamID::pitchEnvDecay, decaySeconds);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }
};

static PitchEnvTests pitchEnvTests;
