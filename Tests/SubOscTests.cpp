#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    struct SubSettings
    {
        float mix    = 1.0f;
        int   wave   = SubWave::sine;
        int   octave = SubOctave::down1;
        int   voices = 1;   // Unison
    };

    // Osc 1 a sine, the filter wide open, full sustain: the sub's level and pitch can be read from the output
    void apply (NorthlightProcessor& processor, const SubSettings& s)
    {
        setValue (processor, ParamID::wave, (float) Waveform::sine);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::subMix, s.mix);
        setValue (processor, ParamID::subWave, (float) s.wave);
        setValue (processor, ParamID::subOctave, (float) s.octave);
        setValue (processor, ParamID::unisonVoices, (float) s.voices);
        setValue (processor, ParamID::unisonDetune, 30.0f);
        setValue (processor, ParamID::unisonWidth, 1.0f);
        setValue (processor, ParamID::unisonPhase, (float) UnisonPhase::randomStart);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    double dB (double ratio) { return 20.0 * std::log10 (juce::jmax (1.0e-12, ratio)); }
}

//==============================================================================
class SubOscTests : public juce::UnitTest
{
public:
    SubOscTests() : juce::UnitTest ("Sub-oscillator", "Voice") {}

    void runTest() override
    {
        beginTest ("Sub Mix 0: off, the sound is exactly as without the sub (whatever its Wave and Octave)");
        {
            NorthlightProcessor plain, withSubSettings;
            plain.prepareToPlay (testSampleRate, testBlockSize);
            setValue (withSubSettings, ParamID::subWave, (float) SubWave::sine);
            setValue (withSubSettings, ParamID::subOctave, (float) SubOctave::down2);
            withSubSettings.prepareToPlay (testSampleRate, testBlockSize);

            Recorder a { plain }, b { withSubSettings };
            a.play (0.5, noteOns ({ 48, 52, 55 }));
            b.play (0.5, noteOns ({ 48, 52, 55 }));
            a.play (0.5, noteOffs ({ 48, 52, 55 }));
            b.play (0.5, noteOffs ({ 48, 52, 55 }));

            expect (a.samples == b.samples && a.right.samples == b.right.samples, "the output changed");
        }

        beginTest ("Plays one or two octaves below Osc 1, as loud as Osc 1 at 100 %");
        {
            for (int octave : { (int) SubOctave::down1, (int) SubOctave::down2 })
            {
                NorthlightProcessor processor;
                apply (processor, { 1.0f, SubWave::sine, octave });
                Recorder rec { processor };
                rec.play (0.6, noteOns ({ 69 }));

                const double subHz = octave == SubOctave::down2 ? 110.0 : 220.0;
                const double otherHz = octave == SubOctave::down2 ? 220.0 : 110.0;
                const double osc1 = rec.toneLevel (0, 0.2, 0.6, 440.0);
                const auto octaveName = SubOctave::names[octave];

                expectWithinAbsoluteError (dB (rec.toneLevel (0, 0.2, 0.6, subHz) / osc1), 0.0, 0.5, octaveName + ": sub level against Osc 1 (dB)");
                expectLessThan (rec.toneLevel (0, 0.2, 0.6, otherHz) / osc1, 0.01, octaveName + ": nothing at the other octave");
            }
        }

        beginTest ("Square: odd harmonics of the sub frequency");
        {
            NorthlightProcessor processor;
            apply (processor, { 1.0f, SubWave::square, SubOctave::down1 });
            Recorder rec { processor };
            rec.play (0.6, noteOns ({ 69 }));

            const double fundamental = rec.toneLevel (0, 0.2, 0.6, 220.0);
            expectWithinAbsoluteError (rec.toneLevel (0, 0.2, 0.6, 660.0) / fundamental, 1.0 / 3.0, 0.03, "third harmonic");
            expectLessThan (rec.toneLevel (0, 0.2, 0.6, 880.0) / fundamental, 0.02, "no fourth harmonic");
        }

        beginTest ("Not copied by Unison: same level with 8 copies, and in the centre");
        {
            NorthlightProcessor one, eight;
            apply (one,   { 1.0f, SubWave::sine, SubOctave::down1, 1 });
            apply (eight, { 1.0f, SubWave::sine, SubOctave::down1, 8 });
            Recorder a { one }, b { eight };
            a.play (0.6, noteOns ({ 69 }));
            b.play (0.6, noteOns ({ 69 }));

            const double subOne   = a.toneLevel (0, 0.2, 0.6, 220.0);
            const double subLeft  = b.toneLevel (0, 0.2, 0.6, 220.0);
            const double subRight = b.right.toneLevel (0, 0.2, 0.6, 220.0);
            expectWithinAbsoluteError (dB (subLeft / subOne), 0.0, 0.3, "level with 8 copies (dB)");
            expectWithinAbsoluteError (dB (subLeft / subRight), 0.0, 0.1, "left against right (dB)");
        }

        beginTest ("Follows Osc 1's pitch: pitch bend");
        {
            NorthlightProcessor processor;
            apply (processor, { 1.0f, SubWave::sine, SubOctave::down1 });
            setValue (processor, ParamID::bendRange, 2.0f);

            auto midi = noteOns ({ 69 });
            midi.addEvent (juce::MidiMessage::pitchWheel (1, 16383), 0);
            Recorder rec { processor };
            rec.play (0.6, midi);

            const double bent = std::exp2 (2.0 / 12.0);
            const double osc1 = rec.toneLevel (0, 0.2, 0.6, 440.0 * bent);
            expectWithinAbsoluteError (dB (rec.toneLevel (0, 0.2, 0.6, 220.0 * bent) / osc1), 0.0, 0.5, "sub bent with Osc 1 (dB)");
        }

        beginTest ("Turning Sub Mix up during a note doesn't click");
        {
            NorthlightProcessor processor;
            apply (processor, { 0.0f, SubWave::sine, SubOctave::down1 });
            Recorder rec { processor };
            rec.play (0.3, noteOns ({ 57 }));
            setValue (processor, ParamID::subMix, 1.0f);
            const int change = rec.play (0.3);

            // The step at the change is no bigger than the steps of the steady sound afterwards
            const float atChange = rec.largestStep (change, 0.0, 0.05);
            const float steady   = rec.largestStep (change, 0.1, 0.3);
            expect (atChange <= steady * 1.05f, "step when Sub Mix changed " + juce::String (atChange) + ", steady " + juce::String (steady));
        }
    }
};

static SubOscTests subOscTests;
