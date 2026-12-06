#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    constexpr int    note   = 57;      // A3
    constexpr double noteHz = 220.0;

    // A host that reports a fixed tempo
    struct FixedTempoPlayHead : juce::AudioPlayHead
    {
        explicit FixedTempoPlayHead (double tempo) : bpm (tempo) {}

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            return info;
        }

        double bpm;
    };
}

//==============================================================================
// Tempo sync: LFO Sync and Delay Sync set the LFO speed and the echo time from a note length
// at the host's tempo (120 BPM when the host gives none).
class SyncTests : public juce::UnitTest
{
public:
    SyncTests() : juce::UnitTest ("Tempo sync", "Voice") {}

    void runTest() override
    {
        beginTest ("Note lengths");
        {
            expectWithinAbsoluteError (SyncDivision::getHz (SyncDivision::quarter, 120.0), 2.0, 1.0e-9);
            expectWithinAbsoluteError (SyncDivision::getHz (SyncDivision::oneBar, 120.0), 0.5, 1.0e-9);
            expectWithinAbsoluteError (SyncDivision::getMs (SyncDivision::eighthDotted, 120.0), 375.0, 1.0e-9);
            expectWithinAbsoluteError (SyncDivision::getMs (SyncDivision::eighthTriplet, 120.0), 500.0 / 3.0, 1.0e-9);
            expectWithinAbsoluteError (SyncDivision::getMs (SyncDivision::sixteenth, 90.0), 166.6667, 1.0e-3);

            // The menu goes from shortest to longest
            for (int d = SyncDivision::thirtySecond + 1; d < SyncDivision::count; ++d)
                expectGreaterThan (SyncDivision::getBeats (d), SyncDivision::getBeats (d - 1), SyncDivision::names[d]);
        }

        beginTest ("Off by default");
        {
            NorthlightProcessor processor;
            expectEquals ((int) getValue (processor, ParamID::lfoSync),   (int) SyncDivision::off);
            expectEquals ((int) getValue (processor, ParamID::delaySync), (int) SyncDivision::off);
        }

        beginTest ("LFO: one cycle per note length at the host's tempo; the Rate knob doesn't matter");
        {
            // Square LFO on pitch, +/-1 semitone: up for the first half of each cycle, down for the second.
            // Synced to 1/4: at 120 BPM a cycle is 0.5 s, so it's down from 0.25 to 0.5 s; at 60 BPM still up.
            const auto pitchAt120 = lfoPitch (120.0);
            const auto pitchAt60  = lfoPitch (60.0);
            const auto noHost     = lfoPitch (0.0);
            expectWithinAbsoluteError (pitchAt120, -1.0, 0.1, "120 BPM");
            expectWithinAbsoluteError (pitchAt60,   1.0, 0.1, "60 BPM");
            expectWithinAbsoluteError (noHost,     -1.0, 0.1, "no host tempo: 120 BPM");
        }

        beginTest ("Delay: the echo comes after the note length at the host's tempo");
        {
            expectWithinAbsoluteError (echoTime (SyncDivision::eighth, 120.0),       0.250, 0.005, "1/8 at 120 BPM");
            expectWithinAbsoluteError (echoTime (SyncDivision::eighth, 90.0),        0.333, 0.005, "1/8 at 90 BPM");
            expectWithinAbsoluteError (echoTime (SyncDivision::eighthDotted, 120.0), 0.375, 0.005, "1/8 D at 120 BPM");
            expectWithinAbsoluteError (echoTime (SyncDivision::eighth, 0.0),         0.250, 0.005, "no host tempo: 120 BPM");
        }

        beginTest ("Delay: the reported tail follows the synced time, up to the longest delay");
        {
            auto tail = [] (int division, double bpm)
            {
                NorthlightProcessor processor;
                FixedTempoPlayHead playHead { bpm };
                processor.setPlayHead (&playHead);
                setValue (processor, ParamID::delayMix, 0.5f);
                setValue (processor, ParamID::delayFeedback, 0.0f);
                setValue (processor, ParamID::delaySync, (float) division);
                processor.prepareToPlay (testSampleRate, testBlockSize);
                render (processor, testBlockSize);   // one block, so it reads the tempo
                const auto seconds = processor.getTailLengthSeconds();
                processor.setPlayHead (nullptr);
                return seconds;
            };

            expectWithinAbsoluteError (tail (SyncDivision::quarter, 120.0), 0.5 + 0.01, 1.0e-3);
            expectWithinAbsoluteError (tail (SyncDivision::quarter, 60.0),  1.0 + 0.01, 1.0e-3);
            expectWithinAbsoluteError (tail (SyncDivision::oneBar, 60.0),   Delay::maxTimeSeconds + 0.01, 1.0e-3,
                                       "4 s is longer than the delay can go");
        }
    }

private:
    // Pitch (semitones from the note) 0.3-0.45 s into a note, with a square LFO synced to 1/4.
    // bpm 0: no play head (the standalone app).
    double lfoPitch (double bpm)
    {
        NorthlightProcessor processor;
        FixedTempoPlayHead playHead { bpm };
        if (bpm > 0.0)
            processor.setPlayHead (&playHead);

        setValue (processor, ParamID::wave, Waveform::sine);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.001f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::lfoShape, LfoShape::square);
        setValue (processor, ParamID::lfoTarget, LfoTarget::pitch);
        setValue (processor, ParamID::lfoDepth, 1.0f / 12.0f);   // +/-1 semitone
        setValue (processor, ParamID::lfoRate, 0.05f);           // ignored while synced
        setValue (processor, ParamID::lfoSync, SyncDivision::quarter);
        processor.prepareToPlay (testSampleRate, testBlockSize);

        Recorder rec { processor };
        const auto start = rec.play (0.5, noteOns ({ note }));
        processor.setPlayHead (nullptr);
        return 12.0 * std::log2 (rec.frequency (start, 0.3, 0.45) / noteHz);
    }

    // When the echo of a short blip starts (echoes only, no feedback), in seconds. bpm 0: no play head.
    double echoTime (int division, double bpm)
    {
        NorthlightProcessor processor;
        FixedTempoPlayHead playHead { bpm };
        if (bpm > 0.0)
            processor.setPlayHead (&playHead);

        setValue (processor, ParamID::wave, Waveform::sine);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.001f);
        setValue (processor, ParamID::decay, 0.01f);
        setValue (processor, ParamID::sustain, 0.0f);
        setValue (processor, ParamID::release, 0.01f);
        setValue (processor, ParamID::delayMode, DelayMode::stereo);
        setValue (processor, ParamID::delayMix, 1.0f);           // echoes only
        setValue (processor, ParamID::delayFeedback, 0.0f);
        setValue (processor, ParamID::delayTone, 20000.0f);
        setValue (processor, ParamID::delayTime, 1000.0f);       // ignored while synced
        setValue (processor, ParamID::delaySync, (float) division);
        processor.prepareToPlay (testSampleRate, testBlockSize);

        Recorder rec { processor };
        const auto start = rec.play (0.6, noteOns ({ note }));
        processor.setPlayHead (nullptr);

        for (size_t i = (size_t) start; i < rec.samples.size(); ++i)
            if (std::abs (rec.samples[i]) > 0.01f)
                return (double) (i - (size_t) start) / testSampleRate;

        return -1.0;
    }
};

static SyncTests syncTests;
