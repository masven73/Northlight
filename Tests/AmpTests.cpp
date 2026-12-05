#include "TestHelpers.h"

using namespace TestHelpers;

//==============================================================================
// Amp Velocity: how much velocity sets a note's volume
class AmpVelocityTests : public juce::UnitTest
{
public:
    AmpVelocityTests() : juce::UnitTest ("Amp velocity", "Voice") {}

    void runTest() override
    {
        // Level of a held sine note at the given velocity, with the given Amp Velocity setting
        auto noteLevel = [] (float sensitivity, juce::uint8 velocity)
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::wave, Waveform::sine);
            setValue (processor, ParamID::cutoff, 20000.0f);
            setValue (processor, ParamID::attack, 0.002f);
            setValue (processor, ParamID::sustain, 1.0f);
            setValue (processor, ParamID::ampVelocity, sensitivity);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            rec.play (0.3, noteOns ({ 57 }, velocity));
            return rec.peak (0, 0.1, 0.3);
        };

        const float soft = 64.0f / 127.0f;

        beginTest ("100 % (the default): the level follows velocity, as in 1.0.0");
        {
            NorthlightProcessor processor;
            expectEquals (getValue (processor, ParamID::ampVelocity), 1.0f);
            expectWithinAbsoluteError (noteLevel (1.0f, 64) / noteLevel (1.0f, 127), soft, 0.01f);
        }

        beginTest ("0 %: every note plays at full level");
        expectWithinAbsoluteError (noteLevel (0.0f, 64) / noteLevel (0.0f, 127), 1.0f, 0.01f);

        beginTest ("50 %: soft notes are halfway between");
        expectWithinAbsoluteError (noteLevel (0.5f, 64) / noteLevel (0.5f, 127), 1.0f - 0.5f * (1.0f - soft), 0.01f);

        beginTest ("The hardest note is equally loud at any setting");
        expectWithinAbsoluteError (noteLevel (0.0f, 127) / noteLevel (1.0f, 127), 1.0f, 0.01f);
    }
};

static AmpVelocityTests ampVelocityTests;
