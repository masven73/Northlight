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
    }

private:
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
