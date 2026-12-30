#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    struct UnisonSettings
    {
        int   voices = 1;
        float detune = 0.0f;   // cents
        float width  = 0.0f;
        float spread = 0.0f;
        int   wave   = Waveform::sine;
        int   mode   = VoiceMode::poly;
        int   phase  = UnisonPhase::randomStart;
    };

    void apply (NorthlightProcessor& processor, const UnisonSettings& s)
    {
        setValue (processor, ParamID::wave, (float) s.wave);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::voiceMode, (float) s.mode);
        setValue (processor, ParamID::unisonVoices, (float) s.voices);
        setValue (processor, ParamID::unisonDetune, s.detune);
        setValue (processor, ParamID::unisonWidth, s.width);
        setValue (processor, ParamID::voiceSpread, s.spread);
        setValue (processor, ParamID::unisonPhase, (float) s.phase);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    // Holds one note (A4 unless given) and records both channels
    Recorder holdNote (NorthlightProcessor& processor, const UnisonSettings& s, int note = 69, double duration = 0.6)
    {
        apply (processor, s);
        Recorder rec { processor };
        rec.play (duration, noteOns ({ note }));
        return rec;
    }

    double rms (const Recording& r, double from, double to)
    {
        const auto [begin, end] = r.range (0, from, to);
        double sum = 0.0;
        for (int i = begin; i < end; ++i)
            sum += (double) r.samples[(size_t) i] * r.samples[(size_t) i];
        return std::sqrt (sum / juce::jmax (1, end - begin));
    }

    double correlation (const Recording& a, const Recording& b, double from, double to)
    {
        const auto [begin, end] = a.range (0, from, to);
        double ab = 0.0, aa = 0.0, bb = 0.0;
        for (int i = begin; i < end; ++i)
        {
            const double x = a.samples[(size_t) i], y = b.samples[(size_t) i];
            ab += x * y; aa += x * x; bb += y * y;
        }
        return ab / std::sqrt (aa * bb + 1.0e-30);
    }

    double cents (double hz, double reference) { return 1200.0 * std::log2 (hz / reference); }
}

//==============================================================================
class UnisonTests : public juce::UnitTest
{
public:
    UnisonTests() : juce::UnitTest ("Unison and voice spread", "Voice") {}

    void runTest() override
    {
        beginTest ("Defaults: one voice per note and no spread, so older presets sound as before");
        {
            NorthlightProcessor processor;
            expectEquals ((int) getValue (processor, ParamID::unisonVoices), 1);
            expectEquals (getValue (processor, ParamID::voiceSpread), 0.0f);
            expectEquals ((int) getValue (processor, ParamID::unisonPhase), (int) UnisonPhase::randomStart);
        }

        beginTest ("Phase Sync: copies start together, so identical copies add up (4 copies: twice one voice's level)");
        {
            NorthlightProcessor a, b, c;
            auto one    = holdNote (a, { 1, 0.0f, 0.0f });
            auto sync   = holdNote (b, { 4, 0.0f, 0.0f, 0.0f, Waveform::sine, VoiceMode::poly, UnisonPhase::syncedStart });
            auto random = holdNote (c, { 4, 0.0f, 0.0f, 0.0f, Waveform::sine, VoiceMode::poly, UnisonPhase::randomStart });

            float largestError = 0.0f;
            for (size_t i = 0; i < one.samples.size(); ++i)
                largestError = juce::jmax (largestError, std::abs (sync.samples[i] - 2.0f * one.samples[i]));
            expectLessThan (largestError, 1.0e-5f);
            expect (random.samples != sync.samples, "Random starts the copies at different points");
        }

        beginTest ("One voice: mono, and Detune and Width change nothing");
        {
            NorthlightProcessor a, b;
            auto plain = holdNote (a, { 1, 0.0f, 0.0f });
            auto wide  = holdNote (b, { 1, 50.0f, 1.0f });
            expect (plain.samples == wide.samples);
            expect (plain.samples == plain.right.samples, "left and right are the same");
        }

        beginTest ("Detune: two voices sit the set number of cents below and above the note");
        {
            NorthlightProcessor processor;
            auto rec = holdNote (processor, { 2, 20.0f, 1.0f });   // Width 100 %: one copy on each side
            const double lowHz  = rec.frequency (0, 0.1, 0.6);
            const double highHz = rec.right.frequency (0, 0.1, 0.6);
            expectWithinAbsoluteError (cents (lowHz, 440.0), -20.0, 0.5);
            expectWithinAbsoluteError (cents (highHz, 440.0), 20.0, 0.5);
        }

        beginTest ("Width 0 keeps the sound in the centre; Width 100 % makes it wide");
        {
            NorthlightProcessor a, b;
            auto centred = holdNote (a, { 4, 15.0f, 0.0f, 0.0f, Waveform::saw });
            expect (centred.samples == centred.right.samples);

            auto wide = holdNote (b, { 4, 15.0f, 1.0f, 0.0f, Waveform::saw });
            expectLessThan (correlation (wide, wide.right, 0.1, 0.6), 0.9);
        }

        beginTest ("About the same loudness with 1 or 8 voices");
        {
            NorthlightProcessor a, b;
            auto one   = holdNote (a, { 1, 20.0f, 0.0f, 0.0f, Waveform::saw });
            auto eight = holdNote (b, { 8, 20.0f, 0.0f, 0.0f, Waveform::saw });
            const double difference = juce::Decibels::gainToDecibels (rms (eight, 0.1, 0.6) / rms (one, 0.1, 0.6));
            expect (std::abs (difference) < 2.0, "8 voices vs 1: " + juce::String (difference, 2) + " dB");
        }

        beginTest ("Changing Voices during a note waits for the next note, without a click");
        {
            NorthlightProcessor processor;
            apply (processor, { 1, 20.0f, 1.0f });
            Recorder rec { processor };
            rec.play (0.3, noteOns ({ 69 }));
            const float steady = rec.largestStep (0, 0.1, 0.3);

            setValue (processor, ParamID::unisonVoices, 8.0f);
            const int changed = rec.play (0.3);
            expectLessThan (rec.largestStep (changed, 0.0, 0.3), steady * 1.05f);
            expect (std::equal (rec.samples.begin() + changed, rec.samples.end(), rec.right.samples.begin() + changed),
                    "still one centred voice");

            rec.play (0.5, noteOffs ({ 69 }));
            const int next = rec.play (0.3, noteOns ({ 69 }));
            expect (! std::equal (rec.samples.begin() + next, rec.samples.end(), rec.right.samples.begin() + next),
                    "the next note has 8 voices, spread across the stereo field");
        }

        beginTest ("Voice Spread 0: every copy plays exactly the note; 100 %: copies drift apart, at most 15 cents");
        {
            NorthlightProcessor a, b;
            auto even = holdNote (a, { 2, 0.0f, 1.0f, 0.0f });
            expectWithinAbsoluteError (cents (even.frequency (0, 0.1, 0.6), 440.0), 0.0, 0.2);
            expectWithinAbsoluteError (cents (even.right.frequency (0, 0.1, 0.6), 440.0), 0.0, 0.2);

            auto spread = holdNote (b, { 2, 0.0f, 1.0f, 1.0f });
            const double leftCents  = cents (spread.frequency (0, 0.1, 0.6), 440.0);
            const double rightCents = cents (spread.right.frequency (0, 0.1, 0.6), 440.0);
            expect (std::abs (leftCents) <= 15.5 && std::abs (rightCents) <= 15.5);
            expectGreaterThan (std::abs (leftCents - rightCents), 0.5);
        }

        beginTest ("Voice Spread is the same on every run (fixed per voice, not random each time)");
        {
            NorthlightProcessor a, b;
            auto first  = holdNote (a, { 4, 15.0f, 0.8f, 0.6f, Waveform::saw });
            auto second = holdNote (b, { 4, 15.0f, 0.8f, 0.6f, Waveform::saw });
            expect (first.samples == second.samples && first.right.samples == second.right.samples);
        }

        beginTest ("Voice Spread with one voice per note: the voice is slightly off pitch, and different from Spread 0");
        {
            NorthlightProcessor a, b;
            auto plain  = holdNote (a, { 1, 0.0f, 0.0f, 0.0f });
            auto spread = holdNote (b, { 1, 0.0f, 0.0f, 1.0f });
            expect (plain.samples != spread.samples);
            expectLessOrEqual (std::abs (cents (spread.frequency (0, 0.1, 0.6), 440.0)), 15.5);
        }

        beginTest ("Legato with unison: a slide to the next note doesn't click on either side");
        {
            NorthlightProcessor processor;
            apply (processor, { 4, 15.0f, 1.0f, 0.3f, Waveform::sine, VoiceMode::legato });
            Recorder rec { processor };
            rec.play (0.4, noteOns ({ 57 }));
            const int slide = rec.play (0.4, noteOns ({ 60 }));
            const float steadyLeft  = rec.largestStep (slide, 0.2, 0.4);
            const float steadyRight = rec.right.largestStep (slide, 0.2, 0.4);
            expectLessThan (rec.largestStep (slide, 0.0, 0.05), steadyLeft * 1.2f);
            expectLessThan (rec.right.largestStep (slide, 0.0, 0.05), steadyRight * 1.2f);
        }

        beginTest ("A full chord with 8 voices each keeps its level and stays finite");
        {
            NorthlightProcessor a, b;
            UnisonSettings one { 1, 20.0f, 1.0f, 0.3f, Waveform::saw };
            UnisonSettings eight { 8, 20.0f, 1.0f, 0.3f, Waveform::saw };
            apply (a, one);
            apply (b, eight);
            const auto chordOne   = render (a, seconds (1.0), noteOns ({ 48, 55, 60, 64 }, 127));
            const auto chordEight = render (b, seconds (1.0), noteOns ({ 48, 55, 60, 64 }, 127));
            expect (chordEight.allFinite);
            expectLessThan (chordEight.peak, chordOne.peak * 2.0f);
        }

        for (const bool oscMod : { false, true })
        {
            beginTest (juce::String ("CPU: 16 notes with 8 voices each, Voice Spread and Drift, the sub, noise, drive and the 24 dB filter")
                       + (oscMod ? ", plus Osc 2 Sync, Ring and FM, and both LFOs" : ""));

            NorthlightProcessor processor;
            apply (processor, { 8, 20.0f, 1.0f, 0.3f, Waveform::saw });
            setValue (processor, ParamID::voiceDrift, 0.3f);
            setValue (processor, ParamID::osc2Mix, 0.5f);
            setValue (processor, ParamID::filterDrive, 0.5f);
            setValue (processor, ParamID::subMix, 0.5f);
            setValue (processor, ParamID::noiseMix, 0.2f);
            setValue (processor, ParamID::filterSlope, (float) FilterSlope::db24);
            setValue (processor, ParamID::cutoff, 2000.0f);
            setValue (processor, ParamID::osc2Sync, oscMod ? 1.0f : 0.0f);
            setValue (processor, ParamID::osc2Ring, oscMod ? 0.5f : 0.0f);
            setValue (processor, ParamID::osc2Fm,   oscMod ? 0.5f : 0.0f);
            setValue (processor, ParamID::lfoDepth,  oscMod ? 0.2f : 0.0f);
            setValue (processor, ParamID::lfo2Depth, oscMod ? 0.2f : 0.0f);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            juce::MidiBuffer chord;
            for (int note = 40; note < 56; ++note)
                chord.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);

            const double audioSeconds = 2.0;
            const auto start = juce::Time::getMillisecondCounterHiRes();
            render (processor, seconds (audioSeconds), chord);
            const double load = (juce::Time::getMillisecondCounterHiRes() - start) / 1000.0 / audioSeconds;

            logMessage ("    CPU load (one core) for 128 voices: " + juce::String (load * 100.0, 1) + " %"
                       #if JUCE_DEBUG
                        + " (Debug build: the Release build is several times faster)"
                       #endif
                        );
           #if ! JUCE_DEBUG
            // A development PC: room to spare (about 18 % in 1.3.0). The GitHub build's shared virtual machines run
            // it two to three times slower and vary from run to run: there it only has to keep up in real time.
            const bool onGitHub = juce::SystemStats::getEnvironmentVariable ("GITHUB_ACTIONS", {}) == "true";
            expectLessThan (load, onGitHub ? 1.0 : 0.5, onGitHub ? "in real time" : "in real time with room to spare");
           #endif
        }
    }
};

static UnisonTests unisonTests;
