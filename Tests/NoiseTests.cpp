#include "TestHelpers.h"

using namespace TestHelpers;

namespace
{
    void applyNoise (NorthlightProcessor& processor, float mix, float cutoff = 20000.0f, int copies = 1)
    {
        setValue (processor, ParamID::wave, (float) Waveform::sine);
        setValue (processor, ParamID::cutoff, cutoff);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        setValue (processor, ParamID::unisonVoices, (float) copies);
        setValue (processor, ParamID::unisonDetune, 0.0f);
        setValue (processor, ParamID::unisonPhase, (float) UnisonPhase::syncedStart);
        setValue (processor, ParamID::noiseMix, mix);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    Recorder holdNotes (NorthlightProcessor& processor, std::initializer_list<int> notes)
    {
        Recorder rec { processor };
        rec.play (1.0, noteOns (notes));
        return rec;
    }

    double getRms (const std::vector<float>& samples)   // of the steady part
    {
        double sum = 0.0;
        for (int i = seconds (0.1); i < seconds (1.0); ++i)
            sum += (double) samples[(size_t) i] * samples[(size_t) i];
        return std::sqrt (sum / seconds (0.9));
    }

    // What the noise adds: the difference from the same notes without it
    std::vector<float> subtract (const Recording& with, const Recording& without)
    {
        std::vector<float> difference (with.samples.size());
        for (size_t i = 0; i < difference.size(); ++i)
            difference[i] = with.samples[i] - without.samples[i];
        return difference;
    }

    double toDb (double ratio) { return 20.0 * std::log10 (juce::jmax (1.0e-12, ratio)); }
}

//==============================================================================
class NoiseTests : public juce::UnitTest
{
public:
    NoiseTests() : juce::UnitTest ("Noise knob", "Voice") {}

    void runTest() override
    {
        beginTest ("Off by default; turned down again, the sound is exactly as if it had never been on");
        {
            NorthlightProcessor plain, turnedDown;
            expectEquals (getValue (plain, ParamID::noiseMix), 0.0f);
            applyNoise (plain, 0.0f);
            applyNoise (turnedDown, 0.5f);
            applyNoise (turnedDown, 0.0f);
            const auto a = holdNotes (plain, { 48, 55 }), b = holdNotes (turnedDown, { 48, 55 });
            expect (a.samples == b.samples && a.right.samples == b.right.samples);
        }

        beginTest ("100 %: as loud as an oscillator playing Noise; 10 %: 20 dB softer");
        {
            NorthlightProcessor plain, full, tenth, oscillator;
            applyNoise (plain, 0.0f);
            applyNoise (full, 1.0f);
            applyNoise (tenth, 0.1f);
            applyNoise (oscillator, 0.0f);
            setValue (oscillator, ParamID::wave, (float) Waveform::noise);

            const auto without   = holdNotes (plain, { 69 });
            const double loud    = getRms (subtract (holdNotes (full, { 69 }), without));
            const double soft    = getRms (subtract (holdNotes (tenth, { 69 }), without));
            const double osc     = getRms (holdNotes (oscillator, { 69 }).samples);
            expectWithinAbsoluteError (toDb (loud / osc), 0.0, 0.3, "against Osc 1 (dB)");
            expectWithinAbsoluteError (toDb (soft / loud), -20.0, 0.3, "10 % (dB)");
        }

        beginTest ("Goes through the filter: a low cutoff takes most of it away");
        {
            NorthlightProcessor openPlain, openNoise, darkPlain, darkNoise;
            applyNoise (openPlain, 0.0f);
            applyNoise (openNoise, 1.0f);
            applyNoise (darkPlain, 0.0f, 300.0f);
            applyNoise (darkNoise, 1.0f, 300.0f);
            const double open = getRms (subtract (holdNotes (openNoise, { 45 }), holdNotes (openPlain, { 45 })));
            const double dark = getRms (subtract (holdNotes (darkNoise, { 45 }), holdNotes (darkPlain, { 45 })));
            expectLessThan (toDb (dark / open), -12.0);
        }

        beginTest ("In the centre and not copied by Unison: the same noise with 1 and 8 copies");
        {
            NorthlightProcessor onePlain, oneNoise, eightPlain, eightNoise;
            applyNoise (onePlain, 0.0f);
            applyNoise (oneNoise, 0.5f);
            applyNoise (eightPlain, 0.0f, 20000.0f, 8);
            applyNoise (eightNoise, 0.5f, 20000.0f, 8);
            const auto noise = holdNotes (eightNoise, { 69 }), plain = holdNotes (eightPlain, { 69 });
            const auto left  = subtract (noise, plain), right = subtract (noise.right, plain.right);
            const auto one   = subtract (holdNotes (oneNoise, { 69 }), holdNotes (onePlain, { 69 }));

            float sides = 0.0f, copies = 0.0f;
            for (size_t i = 0; i < left.size(); ++i)
            {
                sides  = juce::jmax (sides, std::abs (left[i] - right[i]));
                copies = juce::jmax (copies, std::abs (left[i] - one[i]));
            }
            expectLessThan (sides, 1.0e-5f, "left against right");
            expectLessThan (copies, 1.0e-5f, "8 copies against 1");
        }

        beginTest ("Every voice has its own noise: four notes are 6 dB louder than one, not 12");
        {
            NorthlightProcessor plain1, noise1, plain4, noise4;
            applyNoise (plain1, 0.0f);
            applyNoise (noise1, 1.0f);
            applyNoise (plain4, 0.0f);
            applyNoise (noise4, 1.0f);
            const double one  = getRms (subtract (holdNotes (noise1, { 60 }), holdNotes (plain1, { 60 })));
            const double four = getRms (subtract (holdNotes (noise4, { 60, 64, 67, 71 }), holdNotes (plain4, { 60, 64, 67, 71 })));
            expectWithinAbsoluteError (toDb (four / one), 6.0, 0.4);
        }

        beginTest ("Fades in without a click when turned up during a note, and is silent after it");
        {
            NorthlightProcessor processor;
            applyNoise (processor, 0.0f, 400.0f);   // dark: a click would stand out
            Recorder rec { processor };
            rec.play (0.5, noteOns ({ 45 }));
            setValue (processor, ParamID::noiseMix, 1.0f);
            const int change = rec.play (0.6);
            expectLessOrEqual (rec.largestStep (change, 0.0, 0.03), rec.largestStep (change, 0.1, 0.6) * 1.05f);

            const int released = rec.play (2.0, noteOffs ({ 45 }));
            const auto [begin, end] = rec.range (released, 1.5, 2.0);
            float peak = 0.0f;
            for (int i = begin; i < end; ++i)
                peak = juce::jmax (peak, std::abs (rec.samples[(size_t) i]));
            expectLessThan (peak, 1.0e-5f);
        }
    }
};

static NoiseTests noiseTests;
