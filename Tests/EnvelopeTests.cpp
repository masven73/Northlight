#include "TestHelpers.h"
#include "DSP/Envelope.h"

using namespace TestHelpers;

namespace
{
    // Steps an envelope until a condition holds; returns the number of samples taken (or -1 after maxSamples)
    template <typename Env, typename Condition>
    int samplesUntil (Env& env, Condition condition, int maxSamples = seconds (10.0))
    {
        for (int i = 1; i <= maxSamples; ++i)
        {
            const float v = env.getNextSample();
            if (condition (v))
                return i;
        }
        return -1;
    }

    float toDb (float gain) { return juce::Decibels::gainToDecibels (gain, -200.0f); }
}

//==============================================================================
// AnalogEnvelope on its own: timing, curve shape, no jumps
class AnalogEnvelopeTests : public juce::UnitTest
{
public:
    AnalogEnvelopeTests() : juce::UnitTest ("Analog envelope", "DSP") {}

    void runTest() override
    {
        auto makeEnvelope = [] (AnalogEnvelope& env, float a, float d, float s, float r)
        {
            env.setSampleRate (testSampleRate);
            env.setParameters ({ a, d, s, r });
        };

        beginTest ("Attack reaches the top in the Attack time, rising fast at first, never above 1");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.1f, 0.5f, 1.0f, 0.3f);
            env.noteOn();

            float level = 0.0f, previous = 0.0f, atHalf = 0.0f, highest = 0.0f;
            bool rising = true;
            int reachedTop = -1;
            for (int i = 1; i <= seconds (0.2); ++i)
            {
                level = env.getNextSample();
                rising = rising && level >= previous;
                highest = juce::jmax (highest, level);
                previous = level;
                if (i == seconds (0.05)) atHalf = level;
                if (reachedTop < 0 && level >= 1.0f) reachedTop = i;
            }

            expect (rising);
            expectLessOrEqual (highest, 1.0f);
            expectWithinAbsoluteError (reachedTop, seconds (0.1), 2);
            expectGreaterThan (atHalf, 0.6f, "an analog attack is past half way at half the time");
        }

        beginTest ("Decay falls fast at first (Polysix-like), and reaches Sustain 0 in the Decay time");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.001f, 0.5f, 0.0f, 0.3f);
            env.noteOn();
            samplesUntil (env, [] (float v) { return v >= 1.0f; });

            std::vector<float> curve;
            for (int i = 0; i < seconds (0.6); ++i)
                curve.push_back (env.getNextSample());

            const float at20 = toDb (curve[(size_t) seconds (0.1)]);   // 20 % of Decay
            const float at60 = toDb (curve[(size_t) seconds (0.3)]);   // 60 %
            expect (at20 < -5.0f && at20 > -8.0f, "-6 dB at 20 % of Decay, measured " + juce::String (at20));
            expect (at60 < -17.0f && at60 > -25.0f, "-20 dB at 60 % of Decay, measured " + juce::String (at60));

            const auto zeroAt = std::find (curve.begin(), curve.end(), 0.0f) - curve.begin();
            expectWithinAbsoluteError ((int) zeroAt, seconds (0.5), seconds (0.002));
            expect (std::all_of (curve.begin(), curve.end(), [] (float v) { return v >= 0.0f; }), "never below 0");
            expect (env.isActive(), "stays in its sustain (at 0) until the key is let go, as juce::ADSR does");
        }

        beginTest ("Decay stops at a Sustain level above 0 without going under it");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.001f, 0.2f, 0.5f, 0.3f);
            env.noteOn();
            float lowest = 1.0f, level = 0.0f;
            for (int i = 0; i < seconds (0.5); ++i)
            {
                level = env.getNextSample();
                if (i > seconds (0.01))
                    lowest = juce::jmin (lowest, level);
            }
            expectEquals (lowest, 0.5f);
            expectEquals (level, 0.5f);
        }

        beginTest ("Release reaches 0 in the Release time from any level, then the envelope ends");
        {
            for (float sustainLevel : { 1.0f, 0.5f, 0.1f })
            {
                AnalogEnvelope env;
                makeEnvelope (env, 0.001f, 0.05f, sustainLevel, 0.3f);
                env.noteOn();
                for (int i = 0; i < seconds (0.2); ++i)
                    env.getNextSample();

                env.noteOff();
                float lowest = 1.0f;
                const int length = samplesUntil (env, [&] (float v) { lowest = juce::jmin (lowest, v); return ! env.isActive(); });
                expectWithinAbsoluteError (length, seconds (0.3), seconds (0.002));
                expectGreaterOrEqual (lowest, 0.0f);
                expectEquals (env.getNextSample(), 0.0f);
            }
        }

        beginTest ("A note let go during its attack releases from where it got to");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.5f, 0.2f, 0.8f, 0.2f);
            env.noteOn();
            float level = 0.0f;
            for (int i = 0; i < seconds (0.05); ++i)
                level = env.getNextSample();

            env.noteOff();
            const float next = env.getNextSample();
            expectLessThan (next, level);
            expectGreaterThan (next, level * 0.99f);
            expectWithinAbsoluteError (samplesUntil (env, [&] (float) { return ! env.isActive(); }), seconds (0.2), seconds (0.002));
        }

        beginTest ("Retriggering attacks from the current level, without a jump");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.01f, 0.2f, 0.0f, 0.5f);
            env.noteOn();
            float level = 0.0f;
            for (int i = 0; i < seconds (0.1); ++i)
                level = env.getNextSample();

            env.noteOn();
            const float next = env.getNextSample();
            expectGreaterThan (next, level);
            expectLessThan (next - level, 0.05f);
            expectWithinAbsoluteError (samplesUntil (env, [] (float v) { return v >= 1.0f; }), seconds (0.01), seconds (0.01));
        }

        beginTest ("Turning Sustain while a note holds glides there, without a jump");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.001f, 0.05f, 0.8f, 0.3f);
            env.noteOn();
            float previous = 0.0f;
            for (int i = 0; i < seconds (0.2); ++i)
                previous = env.getNextSample();

            env.setParameters ({ 0.001f, 0.05f, 0.2f, 0.3f });
            float biggestStep = 0.0f, level = previous;
            for (int i = 0; i < seconds (0.05); ++i)
            {
                level = env.getNextSample();
                biggestStep = juce::jmax (biggestStep, std::abs (level - previous));
                previous = level;
            }
            expectLessThan (biggestStep, 0.01f);
            expectWithinAbsoluteError (level, 0.2f, 0.001f);
        }

        beginTest ("Key let go before anything sounds, or while idle: the envelope just ends");
        {
            AnalogEnvelope env;
            makeEnvelope (env, 0.1f, 0.2f, 0.5f, 0.3f);
            env.noteOff();
            expect (! env.isActive());

            env.noteOn();
            env.noteOff();   // still at 0
            expect (! env.isActive());
            expectEquals (env.getNextSample(), 0.0f);
        }
    }
};

static AnalogEnvelopeTests analogEnvelopeTests;

//==============================================================================
// Envelope: the Linear curve is juce::ADSR exactly; a curve change waits for silence
class EnvelopeCurveTests : public juce::UnitTest
{
public:
    EnvelopeCurveTests() : juce::UnitTest ("Envelope curve choice", "DSP") {}

    void runTest() override
    {
        const juce::ADSR::Parameters p { 0.02f, 0.1f, 0.4f, 0.15f };

        beginTest ("Linear is juce::ADSR, sample for sample, including a parameter change while releasing");
        {
            Envelope env;
            juce::ADSR reference;
            env.setSampleRate (testSampleRate);
            reference.setSampleRate (testSampleRate);
            env.setCurve (EnvCurve::linear);
            env.setParameters (p);
            reference.setParameters (p);

            env.noteOn();
            reference.noteOn();
            bool same = true;
            for (int i = 0; i < seconds (0.3); ++i)
                same = same && juce::exactlyEqual (env.getNextSample(), reference.getNextSample());

            env.noteOff();
            reference.noteOff();
            for (int i = 0; i < seconds (0.05); ++i)
                same = same && juce::exactlyEqual (env.getNextSample(), reference.getNextSample());

            // As SynthVoice did before 1.3.0: new settings, then restart the release from the current level
            const juce::ADSR::Parameters changed { 0.02f, 0.1f, 0.4f, 0.3f };
            env.setParameters (changed);
            reference.setParameters (changed);
            reference.noteOff();
            for (int i = 0; i < seconds (0.4); ++i)
                same = same && juce::exactlyEqual (env.getNextSample(), reference.getNextSample());

            expect (same);
            expect (env.isActive() == reference.isActive());
        }

        beginTest ("A new curve waits until the envelope is silent, then the next note uses it");
        {
            Envelope env;
            juce::ADSR linearReference;
            AnalogEnvelope analogReference;
            env.setSampleRate (testSampleRate);
            linearReference.setSampleRate (testSampleRate);
            analogReference.setSampleRate (testSampleRate);
            env.setParameters (p);
            linearReference.setParameters (p);
            analogReference.setParameters (p);

            env.setCurve (EnvCurve::linear);
            env.noteOn();
            linearReference.noteOn();
            bool same = true;
            for (int i = 0; i < seconds (0.1); ++i)
                same = same && juce::exactlyEqual (env.getNextSample(), linearReference.getNextSample());

            env.setCurve (EnvCurve::analog);   // mid-note: the linear one carries on
            for (int i = 0; i < seconds (0.1); ++i)
                same = same && juce::exactlyEqual (env.getNextSample(), linearReference.getNextSample());

            env.noteOff();
            linearReference.noteOff();
            while (env.isActive())
                same = same && juce::exactlyEqual (env.getNextSample(), linearReference.getNextSample());
            expect (same, "the sounding note kept its Linear curve");

            env.noteOn();
            analogReference.noteOn();
            for (int i = 0; i < seconds (0.3); ++i)
                same = same && juce::exactlyEqual (env.getNextSample(), analogReference.getNextSample());
            expect (same, "the next note is Analog");
        }
    }
};

static EnvelopeCurveTests envelopeCurveTests;

//==============================================================================
// The curves and Key Track in the synth, measured from the processor's output
class EnvelopeVoiceTests : public juce::UnitTest
{
public:
    EnvelopeVoiceTests() : juce::UnitTest ("Envelope curves and key track", "Voice") {}

    void runTest() override
    {
        beginTest ("Defaults: Linear curves and no key tracking, so older presets sound as before");
        {
            NorthlightProcessor processor;
            expectEquals ((int) getValue (processor, ParamID::ampEnvCurve), (int) EnvCurve::linear);
            expectEquals ((int) getValue (processor, ParamID::filterEnvCurve), (int) EnvCurve::linear);
            expectEquals (getValue (processor, ParamID::filterKeyTrack), 0.0f);
        }

        // A plucked sine (Sustain 0, Decay 0.4 s), with the given amp envelope curve
        auto pluck = [] (int curve)
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::wave, Waveform::sine);
            setValue (processor, ParamID::cutoff, 20000.0f);
            setValue (processor, ParamID::attack, 0.001f);
            setValue (processor, ParamID::decay, 0.4f);
            setValue (processor, ParamID::sustain, 0.0f);
            setValue (processor, ParamID::ampEnvCurve, (float) curve);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            rec.play (0.6, noteOns ({ 57 }));
            return rec;
        };

        beginTest ("Analog amp curve: a pluck falls faster at first and is silent at the end of Decay");
        {
            const auto linear = pluck (EnvCurve::linear);
            const auto analog = pluck (EnvCurve::analog);

            const float linearEarly = linear.peak (0, 0.07, 0.09), analogEarly = analog.peak (0, 0.07, 0.09);
            expectLessThan (analogEarly, linearEarly * 0.75f, "well below the linear curve at 20 % of Decay");
            expectGreaterThan (analogEarly, linearEarly * 0.4f);
            expectLessThan (analog.peak (0, 0.41, 0.6), 1.0e-4f);
            expectLessThan (linear.peak (0, 0.41, 0.6), 1.0e-4f);
        }

        // A saw (110 Hz) through a low-pass that the filter envelope opens by 5 octaves and that closes again in 0.4 s
        auto filterPluck = [] (int curve)
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::cutoff, 200.0f);
            setValue (processor, ParamID::filterEnvAmount, 5.0f);
            setValue (processor, ParamID::filterAttack, 0.001f);
            setValue (processor, ParamID::filterDecay, 0.4f);
            setValue (processor, ParamID::filterSustain, 0.0f);
            setValue (processor, ParamID::filterEnvCurve, (float) curve);
            setValue (processor, ParamID::attack, 0.001f);
            setValue (processor, ParamID::sustain, 1.0f);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            rec.play (0.6, noteOns ({ 45 }));
            return rec;
        };

        beginTest ("Analog filter curve: the filter closes sooner (the bite), and ends at the same cutoff");
        {
            const auto linear = filterPluck (EnvCurve::linear);
            const auto analog = filterPluck (EnvCurve::analog);
            const double harmonic = 110.0 * 16;   // 1760 Hz

            const double linearBright = linear.toneLevel (0, 0.06, 0.1, harmonic);
            const double analogBright = analog.toneLevel (0, 0.06, 0.1, harmonic);
            expectLessThan (analogBright, linearBright * 0.5, "at least 6 dB darker at 20 % of Decay");

            const double linearEnd = linear.toneLevel (0, 0.45, 0.6, 220.0);
            const double analogEnd = analog.toneLevel (0, 0.45, 0.6, 220.0);
            expectWithinAbsoluteError (analogEnd / linearEnd, 1.0, 0.02);
        }

        beginTest ("Switching the curve while a note holds doesn't click");
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::wave, Waveform::sine);
            setValue (processor, ParamID::cutoff, 20000.0f);
            setValue (processor, ParamID::sustain, 0.6f);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            rec.play (0.5, noteOns ({ 57 }, 127));
            setValue (processor, ParamID::ampEnvCurve, EnvCurve::analog);
            setValue (processor, ParamID::filterEnvCurve, EnvCurve::analog);
            const int switched = rec.play (0.5);

            // The 220 Hz sine itself (about 0.15 peak after Gain) moves up to about 0.005 per sample
            expectLessThan (rec.largestStep (switched, 0.0, 0.5), 0.01f);
        }

        // A held saw through a 12 dB low-pass at 1 kHz: level of harmonic 4 relative to the fundamental
        auto brightness = [] (int note, float keyTrack)
        {
            NorthlightProcessor processor;
            setValue (processor, ParamID::cutoff, 1000.0f);
            setValue (processor, ParamID::filterKeyTrack, keyTrack);
            setValue (processor, ParamID::attack, 0.002f);
            setValue (processor, ParamID::sustain, 1.0f);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            Recorder rec { processor };
            rec.play (0.5, noteOns ({ note }));
            const double f0 = juce::MidiMessage::getMidiNoteInHertz (note);
            return juce::Decibels::gainToDecibels (rec.toneLevel (0, 0.1, 0.5, 4 * f0) / rec.toneLevel (0, 0.1, 0.5, f0));
        };

        beginTest ("Key Track 100 %: the cutoff follows the note, so an octave higher has the same tone");
        expectWithinAbsoluteError (brightness (72, 1.0f), brightness (48, 1.0f), 1.0);

        beginTest ("Key Track 0: the cutoff stays put, so higher notes are darker");
        expectLessThan (brightness (72, 0.0f), brightness (48, 0.0f) - 6.0);

        beginTest ("Key Track 50 %: in between");
        {
            const double half = brightness (72, 0.5f) - brightness (48, 0.5f);
            expect (half < -2.0 && half > brightness (72, 0.0f) - brightness (48, 0.0f) + 2.0,
                    "measured " + juce::String (half) + " dB");
        }

        beginTest ("Key Track leaves middle C (C4) untouched");
        {
            auto play = [] (float keyTrack)
            {
                NorthlightProcessor processor;
                setValue (processor, ParamID::cutoff, 800.0f);
                setValue (processor, ParamID::filterKeyTrack, keyTrack);
                processor.prepareToPlay (testSampleRate, testBlockSize);
                Recorder rec { processor };
                rec.play (0.3, noteOns ({ 60 }));
                return rec.samples;
            };
            expect (play (0.0f) == play (1.0f));
        }
    }
};

static EnvelopeVoiceTests envelopeVoiceTests;
