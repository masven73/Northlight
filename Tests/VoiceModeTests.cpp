#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    constexpr int a3 = 57, c4 = 60, e4 = 64, a4 = 69;   // A3 = 220 Hz, A4 = 440 Hz

    // A plain sine through an open filter, so pitch and level are easy to measure
    void setUpSine (NorthlightProcessor& processor, int voiceMode, float glideSeconds = 0.0f)
    {
        setValue (processor, ParamID::wave, Waveform::sine);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::release, 0.05f);
        setValue (processor, ParamID::voiceMode, (float) voiceMode);
        setValue (processor, ParamID::glide, glideSeconds);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    juce::MidiBuffer sustainPedal (bool down)
    {
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, down ? 127 : 0), 0);
        return midi;
    }
}

//==============================================================================
class VoiceModeTests : public juce::UnitTest
{
public:
    VoiceModeTests() : juce::UnitTest ("Voice mode and glide", "Voice") {}

    void runTest() override
    {
        beginTest ("Poly (the default) plays chords");
        {
            NorthlightProcessor processor;
            expectEquals ((int) getValue (processor, ParamID::voiceMode), (int) VoiceMode::poly);
            expectEquals (getValue (processor, ParamID::glide), 0.0f);
            setUpSine (processor, VoiceMode::poly);

            Recorder rec { processor };
            const int chord = rec.play (0.3, noteOns ({ a3, a4 }));
            const double low = rec.toneLevel (chord, 0.1, 0.3, 220.0), high = rec.toneLevel (chord, 0.1, 0.3, 440.0);
            expect (low > 0.01 && high > 0.01, "both notes should sound: " + juce::String (low) + ", " + juce::String (high));
        }

        beginTest ("Poly: when every voice is busy, the note giving up its voice fades out instead of clicking");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::poly);

            // Every voice plays a low sine (slow-moving, so any jump stands out), then one more note takes a voice
            juce::MidiBuffer allVoices;
            for (int i = 0; i < NorthlightProcessor::numVoices; ++i)
                allVoices.addEvent (juce::MidiMessage::noteOn (1, 24 + i, (juce::uint8) 100), 0);

            Recorder rec { processor };
            const int held   = rec.play (0.3, allVoices);
            const int stolen = rec.play (0.1, noteOns ({ 24 + NorthlightProcessor::numVoices }));

            const float normalStep = rec.largestStep (held, 0.1, 0.3);
            expectLessThan (rec.largestStep (stolen, 0.0, 0.02), 2.0f * normalStep, "click when a voice was taken");
        }

        beginTest ("Mono: the newest key sounds, letting it go returns to the key still held");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::mono);

            Recorder rec { processor };
            const int first  = rec.play (0.2, noteOns ({ a3 }));
            const int second = rec.play (0.2, noteOns ({ a4 }));
            const int back   = rec.play (0.2, noteOffs ({ a4 }));
            const int end    = rec.play (0.3, noteOffs ({ a3 }));

            expectWithinAbsoluteError (rec.frequency (first, 0.05, 0.2), 220.0, 1.0);
            expectWithinAbsoluteError (rec.frequency (second, 0.05, 0.2), 440.0, 1.0);
            expect (rec.toneLevel (second, 0.05, 0.2, 220.0) < 0.001, "the first note should have stopped");
            expectWithinAbsoluteError (rec.frequency (back, 0.05, 0.2), 220.0, 1.0);
            expectEquals (rec.peak (end, 0.2, 0.3), 0.0f, "silent after the last key's release");
        }

        beginTest ("Mono: a chord plays only its last note");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::mono);

            Recorder rec { processor };
            const int chord = rec.play (0.3, noteOns ({ a3, c4, a4 }));
            expectWithinAbsoluteError (rec.frequency (chord, 0.05, 0.3), 440.0, 1.0);
        }

        // Amp envelope that falls to a low sustain: a new attack shows up as a jump in level
        auto setUpLowSustain = [] (NorthlightProcessor& processor, int mode)
        {
            setUpSine (processor, mode);
            setValue (processor, ParamID::attack, 0.01f);
            setValue (processor, ParamID::decay, 0.05f);
            setValue (processor, ParamID::sustain, 0.2f);
            setValue (processor, ParamID::release, 0.3f);
        };

        beginTest ("Mono: every note restarts the envelopes, without a click");
        {
            NorthlightProcessor processor;
            setUpLowSustain (processor, VoiceMode::mono);

            Recorder rec { processor };
            const int first  = rec.play (0.4, noteOns ({ a3 }));
            const int second = rec.play (0.2, noteOns ({ a4 }));
            const float sustainLevel = rec.peak (first, 0.3, 0.4);

            expect (rec.peak (second, 0.0, 0.05) > 3.0f * sustainLevel, "no new attack");

            // A sine at 440 Hz moves at most 2*pi*440/48000 of its peak per sample; a hard restart jumps far more
            const float smoothStep = rec.peak (second, 0.0, 0.05) * (float) (juce::MathConstants<double>::twoPi * 440.0 / testSampleRate);
            expect (rec.largestStep (second, 0.0, 0.01) < 1.5f * smoothStep, "click at the note change");
        }

        beginTest ("Legato: a note played while a key is held changes pitch only (no new attack)");
        {
            NorthlightProcessor processor;
            setUpLowSustain (processor, VoiceMode::legato);

            Recorder rec { processor };
            const int first  = rec.play (0.4, noteOns ({ a3 }));
            const int second = rec.play (0.2, noteOns ({ a4 }));
            const float sustainLevel = rec.peak (first, 0.3, 0.4);

            expectWithinAbsoluteError (rec.frequency (second, 0.05, 0.2), 440.0, 1.0);
            expect (rec.peak (second, 0.0, 0.2) < 1.2f * sustainLevel, "the envelope restarted");

            // A detached note (no key held) attacks again, even while the last one is still releasing
            rec.play (0.1, noteOffs ({ a3, a4 }));
            const int detached = rec.play (0.2, noteOns ({ a3 }));
            expect (rec.peak (detached, 0.0, 0.05) > 3.0f * sustainLevel, "a detached note should attack");
        }

        beginTest ("Glide slides the pitch over the Glide time, in semitones");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::mono, 0.2f);

            Recorder rec { processor };
            rec.play (0.2, noteOns ({ a3 }));
            const int slide = rec.play (0.4, noteOns ({ a4 }));

            // Halfway through an octave: half an octave up, 220 * sqrt(2) = 311 Hz
            expectWithinAbsoluteError (rec.frequency (slide, 0.09, 0.11), 220.0 * std::sqrt (2.0), 8.0);
            expect (rec.frequency (slide, 0.02, 0.04) < 260.0, "too fast: " + juce::String (rec.frequency (slide, 0.02, 0.04)));
            expectWithinAbsoluteError (rec.frequency (slide, 0.22, 0.4), 440.0, 1.0);
        }

        beginTest ("Glide off: the pitch jumps");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::mono, 0.0f);

            Recorder rec { processor };
            rec.play (0.2, noteOns ({ a3 }));
            const int jump = rec.play (0.1, noteOns ({ a4 }));
            expectWithinAbsoluteError (rec.frequency (jump, 0.005, 0.05), 440.0, 2.0);
        }

        beginTest ("Legato glides only between overlapping notes");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::legato, 0.2f);
            setValue (processor, ParamID::release, 0.5f);

            Recorder rec { processor };
            rec.play (0.2, noteOns ({ a3 }));
            const int overlapping = rec.play (0.4, noteOns ({ a4 }));
            expectWithinAbsoluteError (rec.frequency (overlapping, 0.09, 0.11), 220.0 * std::sqrt (2.0), 8.0);

            rec.play (0.1, noteOffs ({ a3, a4 }));   // still releasing
            const int detached = rec.play (0.1, noteOns ({ a3 }));
            expectWithinAbsoluteError (rec.frequency (detached, 0.005, 0.05), 220.0, 2.0);
        }

        beginTest ("Poly glide: a voice slides from the note it played last");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::poly, 0.2f);

            Recorder rec { processor };
            rec.play (0.2, noteOns ({ a3 }));
            rec.play (0.2, noteOffs ({ a3 }));        // fully released: the voice is free again
            const int next = rec.play (0.4, noteOns ({ a4 }));
            expectWithinAbsoluteError (rec.frequency (next, 0.09, 0.11), 220.0 * std::sqrt (2.0), 8.0);
            expectWithinAbsoluteError (rec.frequency (next, 0.22, 0.4), 440.0, 1.0);
        }

        beginTest ("Mono with the sustain pedal: the note holds until the pedal comes up");
        {
            NorthlightProcessor processor;
            setUpSine (processor, VoiceMode::mono);

            Recorder rec { processor };
            rec.play (0.05, sustainPedal (true));
            rec.play (0.1, noteOns ({ a3 }));
            const int held = rec.play (0.2, noteOffs ({ a3 }));
            expect (rec.peak (held, 0.15, 0.2) > 0.01f, "the pedal should hold the note");

            const int up = rec.play (0.3, sustainPedal (false));
            expectEquals (rec.peak (up, 0.2, 0.3), 0.0f, "silent after the pedal's release");
        }

        beginTest ("Switching mode while notes are held leaves no hanging notes");
        for (const auto& [from, to] : { std::pair { VoiceMode::poly, VoiceMode::mono }, std::pair { VoiceMode::mono, VoiceMode::poly },
                                       std::pair { VoiceMode::legato, VoiceMode::poly } })
        {
            NorthlightProcessor processor;
            setUpSine (processor, from);

            Recorder rec { processor };
            rec.play (0.2, noteOns ({ a3, c4, e4 }));
            setValue (processor, ParamID::voiceMode, (float) to);
            rec.play (0.1, noteOns ({ a4 }));          // a note in the new mode
            const int end = rec.play (0.3, noteOffs ({ a3, c4, e4, a4 }));
            expectEquals (rec.peak (end, 0.2, 0.3), 0.0f,
                          juce::String (VoiceMode::names[from]) + " -> " + VoiceMode::names[to] + ": still sounding");
        }
    }
};

static VoiceModeTests voiceModeTests;
