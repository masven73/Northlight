#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    // What the arpeggiator sends to the synth, with the time of each event in samples
    struct Event
    {
        int time, note, velocity;
        bool isOn;
    };

    // Runs an Arpeggiator on its own, block by block, like the processor does
    struct ArpPlayer
    {
        ArpPlayer()
        {
            arp.prepare (testSampleRate);
            setValue (processor, ParamID::arpOn, 1.0f);
            arp.process ({}, 1, bpm, {});   // switches on, which tells the synth to let go of all notes
        }

        void set (const char* id, float value) { setValue (processor, id, value); }

        void at (int time, const juce::MidiMessage& message) { input.addEvent (message, time); }
        void press (int time, std::initializer_list<int> notes, int velocity = 100)
        {
            for (int n : notes) at (time, juce::MidiMessage::noteOn (1, n, (juce::uint8) velocity));
        }
        void letGo (int time, std::initializer_list<int> notes)
        {
            for (int n : notes) at (time, juce::MidiMessage::noteOff (1, n));
        }

        // Plays until 'end' (samples). While 'playing', the song position runs from songStart (quarter notes at time 0).
        void run (int end, int blockSize = testBlockSize)
        {
            while (now < end)
            {
                const int n = juce::jmin (blockSize, end - now);
                juce::MidiBuffer block;
                block.addEvents (input, now, n, -now);

                juce::Optional<double> position;
                if (playing)
                    position = songStart + (now - songStartTime) * bpm / (60.0 * testSampleRate);

                for (const auto metadata : arp.process (block, n, bpm, position))
                {
                    const auto m = metadata.getMessage();
                    if (m.isAllNotesOff())   // sent when it is switched on: ends whatever the synth plays
                        events.push_back ({ now + metadata.samplePosition, -1, 0, false });
                    else if (m.isNoteOnOrOff())
                        events.push_back ({ now + metadata.samplePosition, m.getNoteNumber(), m.getVelocity(), m.isNoteOn() });
                    else
                        others.addEvent (m, now + metadata.samplePosition);
                }
                now += n;
            }
        }

        void playFrom (double quarterNote) { playing = true; songStart = quarterNote; songStartTime = now; }

        std::vector<Event> starts() const
        {
            std::vector<Event> result;
            for (const auto& e : events)
                if (e.isOn)
                    result.push_back (e);
            return result;
        }

        juce::String notes() const
        {
            juce::StringArray result;
            for (const auto& e : starts())
                result.add (juce::String (e.note));
            return result.joinIntoString (" ");
        }

        juce::String times() const
        {
            juce::StringArray result;
            for (const auto& e : starts())
                result.add (juce::String (e.time));
            return result.joinIntoString (" ");
        }

        // The notes still sounding at the end
        int numSounding() const
        {
            std::array<bool, 128> sounding {};
            for (const auto& e : events)
            {
                if (e.note < 0) sounding.fill (false);
                else            sounding[(size_t) e.note] = e.isOn;
            }
            return (int) std::count (sounding.begin(), sounding.end(), true);
        }

        NorthlightProcessor processor;   // only for its parameters
        Arpeggiator arp { processor.apvts };
        juce::MidiBuffer input, others;
        std::vector<Event> events;
        int    now = 0;
        double bpm = 120.0;
        bool   playing = false;
        double songStart = 0.0;
        int    songStartTime = 0;
    };

    constexpr int sixteenth = 6000;   // samples, at 120 BPM
}

//==============================================================================
class ArpeggiatorTests : public juce::UnitTest
{
public:
    ArpeggiatorTests() : juce::UnitTest ("Arpeggiator", "DSP") {}

    void runTest() override
    {
        beginTest ("Off by default: the MIDI goes through untouched");
        {
            NorthlightProcessor processor;
            Arpeggiator arp { processor.apvts };
            arp.prepare (testSampleRate);
            const auto midi = noteOns ({ 60, 64 });
            expect (&arp.process (midi, 512, 120.0, {}) == &midi);
        }

        beginTest ("Modes and Range");
        {
            expectEquals (pattern (ArpMode::up,     1, 7), juce::String ("60 64 67 60 64 67 60"));
            expectEquals (pattern (ArpMode::up,     3, 10), juce::String ("60 64 67 72 76 79 84 88 91 60"));
            expectEquals (pattern (ArpMode::down,   2, 7), juce::String ("79 76 72 67 64 60 79"));
            expectEquals (pattern (ArpMode::upDown, 1, 9), juce::String ("60 64 67 64 60 64 67 64 60"));
            expectEquals (pattern (ArpMode::upDown, 2, 11), juce::String ("60 64 67 72 76 79 76 72 67 64 60"));

            const auto random = juce::StringArray::fromTokens (pattern (ArpMode::randomOrder, 2, 200), " ", {});
            for (int i = 0; i < random.size(); ++i)
            {
                expect (juce::StringArray ({ "60", "64", "67", "72", "76", "79" }).contains (random[i]));
                expect (i == 0 || random[i] != random[i - 1], "no note twice in a row");
            }
            for (auto* n : { "60", "64", "67", "72", "76", "79" })
                expect (random.contains (n), "every note is used");
        }

        beginTest ("One key: every step the same note, in every mode, and an octave lower above the MIDI range");
        {
            for (int mode = 0; mode < ArpMode::count; ++mode)
            {
                ArpPlayer p;
                p.set (ParamID::arpMode, (float) mode);
                p.press (0, { 60 });
                p.run (3 * sixteenth);
                expectEquals (p.notes(), juce::String ("60 60 60"));
            }

            ArpPlayer high;
            high.set (ParamID::arpRange, ArpRange::threeOctaves);
            high.press (0, { 120 });
            high.run (3 * sixteenth);
            expectEquals (high.notes(), juce::String ("120 120 120"));
        }

        beginTest ("Speed: a note length at the tempo, or the Rate slider, in any block size");
        {
            for (int blockSize : { 1, 64, 511, 4096 })
            {
                ArpPlayer p;
                p.press (100, { 60, 64 });
                p.run (4 * sixteenth, blockSize);
                expectEquals (p.times(), juce::String ("100 6100 12100 18100"), "1/16 at 120 BPM from the first key");
            }

            ArpPlayer slow;
            slow.bpm = 60.0;
            slow.set (ParamID::arpSync, SyncDivision::eighth);
            slow.press (0, { 60 });
            slow.run (60000);
            expectEquals (slow.times(), juce::String ("0 24000 48000"), "1/8 at 60 BPM");

            ArpPlayer rate;
            rate.set (ParamID::arpSync, SyncDivision::off);
            rate.set (ParamID::arpRate, 10.0f);
            rate.press (0, { 60 });
            rate.run (12000);
            const auto starts = rate.starts();
            expectEquals ((int) starts.size(), 3);
            expectWithinAbsoluteError (starts[1].time, 4800, 1, "10 steps a second");
            expectWithinAbsoluteError (starts[2].time, 9600, 1);
        }

        beginTest ("Gate and velocity");
        {
            ArpPlayer p;
            p.set (ParamID::arpGate, 0.5f);
            p.press (0, { 60 }, 90);
            p.press (0, { 64 }, 40);
            p.run (2 * sixteenth);
            expectEquals ((int) p.events.size(), 4);
            expectWithinAbsoluteError (p.events[1].time, 3000, 1, "half a step");
            expect (! p.events[1].isOn);
            expectEquals (p.events[0].velocity, 90);
            expectEquals (p.events[2].velocity, 40, "each key keeps its own velocity");

            // 100 %: the next note starts before the last one ends, so Legato ties them
            ArpPlayer tied;
            tied.set (ParamID::arpGate, 1.0f);
            tied.press (0, { 60, 64 });
            tied.run (sixteenth + 1);
            expectEquals ((int) tied.events.size(), 3);
            expect (tied.events[1].isOn && tied.events[1].note == 64);
            expect (! tied.events[2].isOn && tied.events[2].note == 60);
            expectEquals (tied.events[2].time, tied.events[1].time);
        }

        beginTest ("In a playing song the steps are on the beat");
        {
            // The song starts at 0.1 quarter notes: 1/16 steps at 0.25, 0.5, ... (3600, 9600, ... samples)
            for (int blockSize : { 64, 512, 1000 })
            {
                ArpPlayer p;
                p.playFrom (0.1);
                p.press (10, { 60, 64 });
                p.run (16000, blockSize);
                expectNear (p, { 3600, 9600, 15600 }, "a key too late for its step waits for the next one");
            }

            // Just after the beat: played at once, and the next step is on the beat again
            ArpPlayer late;
            late.playFrom (0.0);
            late.press (1000, { 60 });
            late.run (13000);
            expectNear (late, { 1000, 6000, 12000 }, "played by hand, a little late");

            // Notes placed on the beat, as in a DAW: a whole chord change exactly on a step
            ArpPlayer exact;
            exact.playFrom (0.0);
            exact.press (0, { 60, 64 });
            exact.letGo (4 * sixteenth, { 60, 64 });
            exact.press (4 * sixteenth, { 62, 65 });
            exact.run (8 * sixteenth - 10);
            expectEquals (exact.notes(), juce::String ("60 64 60 64 62 65 62 65"));
            expectNear (exact, { 0, 6000, 12000, 18000, 24000, 30000, 36000, 42000 }, "on every step");
        }

        beginTest ("Jumps in the song: loops and starting somewhere else");
        {
            // A loop of one bar (4 quarter notes), going round where a block ends
            ArpPlayer loop;
            loop.press (0, { 60 });
            for (int bar = 0; bar < 3; ++bar)
            {
                loop.playFrom (0.0);
                loop.run ((bar + 1) * 96000, 480);
            }
            const auto starts = loop.starts();
            expectEquals ((int) starts.size(), 48, "16 steps per bar, none missing or doubled");
            for (size_t i = 0; i < starts.size(); ++i)
                expectWithinAbsoluteError (starts[i].time, (int) i * sixteenth, 2);

            // The loop's end falls inside a block: hosts then report the new position at the next block
            ArpPlayer inside;
            inside.press (0, { 60 });
            inside.playFrom (0.0);
            inside.run (24100, 100);                       // 100 samples past the loop's end at 1.0
            inside.playFrom (100.0 / 24000.0);             // = 100 samples after its start
            inside.run (48000, 100);
            expectEquals ((int) inside.starts().size(), 8, "the step at the loop's start is played once");

            ArpPlayer moved;
            moved.press (0, { 60 });
            moved.playFrom (0.0);
            moved.run (7680);
            moved.playFrom (10.15);                        // next step at 10.25: 2400 samples later
            moved.run (7680 + 2500);
            expectNear (moved, { 0, 6000, 7680 + 2400 }, "on the beat after a jump");
        }

        beginTest ("Letting go of the keys stops at once; a changed chord goes on");
        {
            ArpPlayer p;
            p.set (ParamID::arpGate, 1.0f);
            p.press (0, { 60, 64 });
            p.letGo (7000, { 60, 64 });
            p.run (30000);
            expectEquals (p.notes(), juce::String ("60 64"));
            expectEquals (p.events.back().time, 7000);
            expectEquals (p.numSounding(), 0);

            ArpPlayer change;
            change.press (0, { 60, 64 });
            change.press (7000, { 67 });
            change.letGo (7001, { 60 });
            change.run (4 * sixteenth);
            expectEquals (change.times(), juce::String ("0 6000 12000 18000"));
        }

        beginTest ("Hold and the sustain pedal keep the keys until new ones are played");
        {
            for (bool usePedal : { false, true })
            {
                ArpPlayer p;
                if (usePedal) p.at (0, juce::MidiMessage::controllerEvent (1, 64, 127));
                else          p.set (ParamID::arpHold, 1.0f);

                p.press (0, { 60, 64 });
                p.letGo (1000, { 60, 64 });
                p.press (13000, { 50, 53 });   // new keys: they replace the old ones, in the same rhythm
                p.letGo (14000, { 50, 53 });
                p.run (5 * sixteenth);
                expectEquals (p.notes(), juce::String ("60 64 60 50 53"));
                expectEquals (p.times(), juce::String ("0 6000 12000 18000 24000"));

                if (usePedal) p.at (5 * sixteenth, juce::MidiMessage::controllerEvent (1, 64, 0));
                else          p.set (ParamID::arpHold, 0.0f);
                p.run (10 * sixteenth);
                expectEquals ((int) p.starts().size(), 5, "ends when it's let go");
                expectEquals (p.numSounding(), 0);
                expect (! containsPedal (p.others), "the pedal doesn't reach the synth");
            }

            ArpPlayer song;
            song.set (ParamID::arpHold, 1.0f);
            song.playFrom (0.0);
            song.press (0, { 60 });
            song.letGo (1000, { 60 });
            song.run (2 * sixteenth);
            song.playing = false;
            song.run (6 * sixteenth);
            expectEquals (song.numSounding(), 0);
            expectEquals ((int) song.starts().size(), 2, "the song stops: the held notes end too");
        }

        beginTest ("Other MIDI goes through, at its time");
        {
            ArpPlayer p;
            p.at (700, juce::MidiMessage::pitchWheel (1, 9000));
            p.at (701, juce::MidiMessage::controllerEvent (1, 1, 55));
            p.run (1000);
            int found = 0;
            for (const auto m : p.others)
                if ((m.samplePosition == 700 && m.getMessage().isPitchWheel()) || (m.samplePosition == 701 && m.getMessage().isControllerOfType (1)))
                    ++found;
            expectEquals (found, 2);
        }

        beginTest ("Anything can happen in any order: no note is left hanging");
        {
            juce::Random random (17);
            for (int round = 0; round < 40; ++round)
            {
                ArpPlayer p;
                std::array<bool, 128> pressed {};
                for (int step = 0; step < 150; ++step)
                {
                    const int time = p.now, note = 40 + random.nextInt (12);
                    switch (random.nextInt (10))
                    {
                        case 0:  p.set (ParamID::arpOn, random.nextBool() ? 1.0f : 0.0f);                       break;
                        case 1:  p.set (ParamID::arpHold, random.nextBool() ? 1.0f : 0.0f);                     break;
                        case 2:  p.set (ParamID::arpGate, random.nextBool() ? 1.0f : 0.3f);                     break;
                        case 3:  p.set (ParamID::arpMode, (float) random.nextInt (ArpMode::count));             break;
                        case 4:  p.set (ParamID::arpSync, (float) random.nextInt (SyncDivision::eighth));       break;
                        case 5:  p.at (time, juce::MidiMessage::controllerEvent (1, 64, random.nextBool() ? 127 : 0)); break;
                        case 6:  if (random.nextBool()) p.playFrom (random.nextDouble() * 8.0); else p.playing = false; break;
                        default:
                            pressed[(size_t) note] = ! pressed[(size_t) note];
                            if (pressed[(size_t) note]) p.press (time, { note }); else p.letGo (time, { note });
                            break;
                    }
                    p.run (time + 1 + random.nextInt (4000), 256);
                }

                // Everything is let go, with the arpeggiator on or off
                for (int n = 0; n < 128; ++n)
                    if (pressed[(size_t) n])
                        p.letGo (p.now, { n });
                p.at (p.now, juce::MidiMessage::controllerEvent (1, 64, 0));
                p.set (ParamID::arpHold, 0.0f);
                p.run (p.now + 20000);
                const auto before = p.events.size();
                p.run (p.now + 20000);
                expectEquals (p.numSounding(), 0, "round " + juce::String (round));
                expect (p.events.size() == before, "and no new ones start");
            }
        }

        beginTest ("In the synth: switched on and off with a chord held, and silent after the keys are up");
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::release, 0.01f);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            rec.play (0.3, noteOns ({ 57, 69 }));                      // both notes together
            setValue (processor, ParamID::arpOn, 1.0f);
            const auto on = rec.play (0.5);                            // 1/16 at 120 BPM: 0.125 s each, 57 first
            const double low = rec.toneLevel (on, 0.02, 0.07, 220.0), low2 = rec.toneLevel (on, 0.145, 0.195, 220.0);
            expectGreaterThan (low, 10.0 * low2, "one note at a time");
            expectLessThan ((double) rec.peak (on, 0.105, 0.12), 0.01, "a gap after the gate");

            rec.play (0.1, noteOffs ({ 57, 69 }));
            const auto quiet = rec.play (0.3);
            expectLessThan (rec.peak (quiet, 0.0, 0.3), 1.0e-3f);

            // Switched off with the keys down: silent, and the next key plays normally
            rec.play (0.2, noteOns ({ 57 }));
            setValue (processor, ParamID::arpOn, 0.0f);
            rec.play (0.1);
            const auto off = rec.play (0.3);
            expectLessThan (rec.peak (off, 0.0, 0.3), 1.0e-3f);
            rec.play (0.05, noteOffs ({ 57 }));
            const auto normal = rec.play (0.4, noteOns ({ 57 }));
            expectGreaterThan (rec.peak (normal, 0.35, 0.4), 0.01f, "a held note sounds on");
        }
    }

private:
    static juce::String pattern (int mode, int octaves, int steps)
    {
        ArpPlayer p;
        p.set (ParamID::arpMode, (float) mode);
        p.set (ParamID::arpRange, (float) (octaves - 1));
        p.press (0, { 67, 60, 64 });   // in any order
        p.run (steps * sixteenth);
        return p.notes();
    }

    static bool containsPedal (const juce::MidiBuffer& midi)
    {
        for (const auto m : midi)
            if (m.getMessage().isControllerOfType (64))
                return true;
        return false;
    }

    // Note starts within a sample or two of these times (the song position is calculated, so it can round either way)
    void expectNear (const ArpPlayer& p, std::initializer_list<int> times, const juce::String& what)
    {
        const auto starts = p.starts();
        expectEquals ((int) starts.size(), (int) times.size(), what + ": " + p.times());
        size_t i = 0;
        for (int time : times)
            if (i < starts.size())
                expectWithinAbsoluteError (starts[i++].time, time, 2, what);
    }
};

static ArpeggiatorTests arpeggiatorTests;
