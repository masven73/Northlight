#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    constexpr int    note   = 57;      // A3
    constexpr double noteHz = 220.0;

    // One LFO's parameter IDs, so each test can run on both
    struct Ids { const char *shape, *target, *sync, *rate, *fadeIn, *depth, *free; };

    constexpr Ids lfo1 { ParamID::lfoShape,  ParamID::lfoTarget,  ParamID::lfoSync,  ParamID::lfoRate,
                         ParamID::lfoFadeIn,  ParamID::lfoDepth,  ParamID::lfoFree };
    constexpr Ids lfo2 { ParamID::lfo2Shape, ParamID::lfo2Target, ParamID::lfo2Sync, ParamID::lfo2Rate,
                         ParamID::lfo2FadeIn, ParamID::lfo2Depth, ParamID::lfo2Free };

    // A host playing (or stopped) at 120 BPM from the given song position, in quarter notes
    struct SongPlayHead : juce::AudioPlayHead
    {
        SongPlayHead (double startPosition, bool isPlaying) : quarterNotes (startPosition), playing (isPlaying) {}

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (120.0);
            info.setIsPlaying (playing);
            info.setPpqPosition (quarterNotes);
            if (playing)
                quarterNotes += 2.0 * testBlockSize / testSampleRate;   // read once per block
            return info;
        }

        mutable double quarterNotes;
        bool playing;
    };
}

//==============================================================================
// LFO 2, and what both LFOs got in 1.4.0: Free, Fade In, the target Pan and the shape Smooth Rnd.
class LfoModTests : public juce::UnitTest
{
public:
    LfoModTests() : juce::UnitTest ("LFO 1 and 2", "Voice") {}

    void runTest() override
    {
        testOffByDefault();
        testSameAsLfo1();
        testAddUp();
        testFadeIn();
        testFree();
        testSongPosition();
        testPan();
        testRandomFollowing();
    }

private:
    static double semitonesAbove (double hz) { return 12.0 * std::log2 (hz / noteHz); }

    // A plain sine note, prepared to play
    static void setUpSine (NorthlightProcessor& processor)
    {
        setValue (processor, ParamID::wave, Waveform::sine);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.001f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::release, 0.01f);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    static void setUpLfo (NorthlightProcessor& processor, const Ids& ids, int target, float rate, float depth,
                          int shape = LfoShape::square)
    {
        setValue (processor, ids.target, (float) target);
        setValue (processor, ids.shape, (float) shape);
        setValue (processor, ids.rate, rate);
        setValue (processor, ids.depth, depth);
    }

    void testOffByDefault()
    {
        beginTest ("LFO 2, Free and Fade In are off by default, and with Depth 0 nothing else matters");

        auto render = [] (bool changed)
        {
            NorthlightProcessor p;
            setUpSine (p);
            if (changed)
            {
                setUpLfo (p, lfo2, LfoTarget::cutoff, 9.0f, 0.0f);
                setValue (p, lfo2.free, 1.0f);
                setValue (p, lfo2.fadeIn, 1.0f);
            }
            Recorder rec { p };
            rec.play (0.3, noteOns ({ note }));
            return rec.samples;
        };
        expect (render (false) == render (true));

        NorthlightProcessor processor;
        expectEquals (getValue (processor, lfo2.depth), 0.0f);
        for (const auto& ids : { lfo1, lfo2 })
        {
            expectEquals (getValue (processor, ids.free), 0.0f);
            expectEquals (getValue (processor, ids.fadeIn), 0.0f);
        }
    }

    void testSameAsLfo1()
    {
        beginTest ("LFO 2 does exactly what LFO 1 does, on every target");

        for (int target = 0; target < LfoTarget::count; ++target)
        {
            auto render = [target] (const Ids& ids)
            {
                NorthlightProcessor p;
                setValue (p, ParamID::osc2Mix, 0.5f);
                setValue (p, ParamID::wave, Waveform::pulse);
                setValue (p, ids.fadeIn, 0.1f);
                setUpLfo (p, ids, target, 6.0f, 0.5f, LfoShape::sine);
                p.prepareToPlay (testSampleRate, testBlockSize);
                Recorder rec { p };
                rec.play (0.4, noteOns ({ note }));
                return rec.samples;
            };
            NorthlightProcessor plain;
            setValue (plain, ParamID::osc2Mix, 0.5f);
            setValue (plain, ParamID::wave, Waveform::pulse);
            plain.prepareToPlay (testSampleRate, testBlockSize);
            Recorder still { plain };
            still.play (0.4, noteOns ({ note }));

            const auto one = render (lfo1);
            expect (one == render (lfo2), LfoTarget::names[target]);
            expect (one != still.samples, LfoTarget::names[target] + " does nothing");
        }
    }

    void testAddUp()
    {
        beginTest ("Both LFOs on the same target add up");
        NorthlightProcessor processor;
        setUpSine (processor);
        setUpLfo (processor, lfo1, LfoTarget::pitch, 1.0f, 0.5f);    // +/- 6 semitones, 1 s
        setUpLfo (processor, lfo2, LfoTarget::pitch, 2.0f, 0.25f);   // +/- 3 semitones, 0.5 s
        Recorder rec { processor };
        const auto start = rec.play (1.0, noteOns ({ note }));
        expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.05, 0.24)),  9.0, 0.05);
        expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.30, 0.49)),  3.0, 0.05);
        expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.55, 0.74)), -3.0, 0.05);
        expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.80, 0.99)), -9.0, 0.05);
    }

    void testFadeIn()
    {
        beginTest ("Fade In: Depth is reached after the set time, again for each new note but not in a legato slide");

        for (const int mode : { (int) VoiceMode::mono, (int) VoiceMode::legato })
        {
            NorthlightProcessor processor;
            setUpSine (processor);
            setValue (processor, ParamID::voiceMode, (float) mode);
            setUpLfo (processor, lfo2, LfoTarget::pitch, 0.05f, 1.0f);   // up an octave for 10 s
            setValue (processor, lfo2.fadeIn, 0.4f);
            Recorder rec { processor };
            const auto first = rec.play (0.8, noteOns ({ note }));
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (first, 0.0, 0.02)),  0.3, 0.3);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (first, 0.18, 0.22)), 6.0, 0.3);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (first, 0.45, 0.75)), 12.0, 0.05);

            const auto second = rec.play (0.3, noteOns ({ note + 2 }));   // the first key is still held
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (second, 0.18, 0.22)) - 2.0,
                                       mode == VoiceMode::legato ? 12.0 : 6.0, 0.3, VoiceMode::names[mode]);
        }

        beginTest ("Fade In starting again in the middle of a Mono sound doesn't click");
        NorthlightProcessor processor;
        setUpSine (processor);
        setValue (processor, ParamID::voiceMode, (float) VoiceMode::mono);
        setUpLfo (processor, lfo2, LfoTarget::volume, 1.0f, 1.0f, LfoShape::sine);
        setValue (processor, lfo2.free, 1.0f);
        setValue (processor, lfo2.fadeIn, 0.2f);
        Recorder rec { processor };
        rec.play (0.75, noteOns ({ note }));   // the tremolo is at its quietest
        const auto second = rec.play (0.5, noteOns ({ note }));
        const float loudest = 0.25f * (float) (juce::MathConstants<double>::twoPi * noteHz / testSampleRate);
        expectLessThan (rec.largestStep (second, -0.001, 0.05), loudest * 1.5f);
    }

    void testFree()
    {
        beginTest ("Free: a note joins the running LFO; off: the LFO starts over");

        for (const auto& ids : { lfo1, lfo2 })
        {
            for (const bool runsFree : { false, true })
            {
                NorthlightProcessor processor;
                setUpSine (processor);
                setUpLfo (processor, ids, LfoTarget::pitch, 1.0f, 1.0f);   // up for 0.5 s, down for 0.5 s
                setValue (processor, ids.free, runsFree ? 1.0f : 0.0f);
                Recorder rec { processor };
                rec.play (0.6);
                const auto start = rec.play (0.35, noteOns ({ note }));
                expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.02, 0.33)), runsFree ? -12.0 : 12.0, 0.05);
            }
        }
    }

    void testSongPosition()
    {
        beginTest ("Free and Sync: on the beat of the song while the host plays, running on by itself when it's stopped");

        for (const bool playing : { true, false })
        {
            NorthlightProcessor processor;
            SongPlayHead playHead { 17.5, playing };   // halfway through a quarter note: a square LFO is down
            processor.setPlayHead (&playHead);
            setUpSine (processor);
            setUpLfo (processor, lfo2, LfoTarget::pitch, 5.0f, 1.0f);
            setValue (processor, lfo2.sync, (float) SyncDivision::quarter);
            setValue (processor, lfo2.free, 1.0f);
            Recorder rec { processor };
            const auto start = rec.play (0.5, noteOns ({ note }));
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.02, 0.24)), playing ? -12.0 : 12.0, 0.05);
            expectWithinAbsoluteError (semitonesAbove (rec.frequency (start, 0.27, 0.49)), playing ? 12.0 : -12.0, 0.05);
            processor.setPlayHead (nullptr);
        }
    }

    void testPan()
    {
        beginTest ("Target Pan: all the way right, then left, at Depth 100 %");
        NorthlightProcessor processor;
        setUpSine (processor);
        setUpLfo (processor, lfo1, LfoTarget::pan, 1.0f, 1.0f);
        Recorder rec { processor };
        const auto start = rec.play (1.0, noteOns ({ note }));
        const float full = rec.right.peak (start, 0.1, 0.45);
        expectGreaterThan (full, 0.05f);
        expectLessThan (rec.peak (start, 0.1, 0.45), full * 0.001f);
        expectWithinAbsoluteError (rec.peak (start, 0.6, 0.95), full, full * 0.01f);
        expectLessThan (rec.right.peak (start, 0.6, 0.95), full * 0.001f);
    }

    void testRandomFollowing()
    {
        beginTest ("Following a clock, the random shapes are the same in every voice but differ between the LFOs");
        const double increment = 10.0 / testSampleRate;

        for (const int shape : { (int) LfoShape::randomSteps, (int) LfoShape::smoothRandom })
        {
            Lfo early { 0 }, late { 0 }, other { 1 };
            for (auto* lfo : { &early, &late, &other })
            {
                lfo->prepare (testSampleRate);
                lfo->setShape (shape);
            }

            early.startAt (0.0);
            other.startAt (0.0);
            double position = 0.0, largestStep = 0.0, difference = 0.0, last = 0.0;
            bool same = true;

            for (int block = 0; block < 200; ++block)
            {
                early.follow (position);
                other.follow (position);
                if (block == 50)
                    late.startAt (position);
                else
                    late.follow (position);

                for (int i = 0; i < testBlockSize; ++i)
                {
                    const double value = early.getNextSample (increment), lateValue = late.getNextSample (increment);
                    difference = juce::jmax (difference, std::abs (value - other.getNextSample (increment)));
                    if (block > 55)
                        same = same && std::abs (value - lateValue) < 1.0e-3;
                    if (block + i > 0)
                        largestStep = juce::jmax (largestStep, std::abs (value - last));
                    last = value;
                }
                position += increment * testBlockSize;
            }

            expect (same, LfoShape::names[shape]);
            expectGreaterThan (difference, 0.5, LfoShape::names[shape]);

            // Smooth Rnd moves at most 2 in one cycle, steepest (pi / 2 times the average) in the middle
            if (shape == LfoShape::smoothRandom)
                expectLessThan (largestStep, 2.0 * juce::MathConstants<double>::halfPi * increment * 1.01);
        }
    }
};

static LfoModTests lfoModTests;
