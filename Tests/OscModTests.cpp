#include "TestHelpers.h"
#include "DSP/Oscillator.h"

using namespace TestHelpers;

namespace
{
    struct OscModSettings
    {
        int   wave1 = Waveform::sine, wave2 = Waveform::sine;
        float mix = 1.0f, ring = 0.0f, fm = 0.0f;
        bool  sync = false;
        float octave = 0.0f, semi = 0.0f;
    };

    // The filter wide open, full sustain, no Detune: the oscillators can be measured from the output
    void apply (NorthlightProcessor& processor, const OscModSettings& s)
    {
        setValue (processor, ParamID::wave, (float) s.wave1);
        setValue (processor, ParamID::osc2Wave, (float) s.wave2);
        setValue (processor, ParamID::osc2Octave, s.octave);
        setValue (processor, ParamID::osc2Semi, s.semi);
        setValue (processor, ParamID::osc2Detune, 0.0f);
        setValue (processor, ParamID::osc2Mix, s.mix);
        setValue (processor, ParamID::osc2Ring, s.ring);
        setValue (processor, ParamID::osc2Fm, s.fm);
        setValue (processor, ParamID::osc2Sync, s.sync ? 1.0f : 0.0f);
        setValue (processor, ParamID::cutoff, 20000.0f);
        setValue (processor, ParamID::attack, 0.002f);
        setValue (processor, ParamID::sustain, 1.0f);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    double dB (double ratio) { return 20.0 * std::log10 (juce::jmax (1.0e-12, ratio)); }

    // How much of a one-second signal is NOT a multiple of 'hz' (whole Hz), in dB below the whole signal:
    // aliasing, or a second pitch
    double inharmonicLevel (const std::vector<float>& samples, int hz)
    {
        Recording rec { samples };
        double total = 0.0, harmonic = 0.0, mean = 0.0;
        for (auto v : samples)
        {
            total += (double) v * v;
            mean  += v;
        }
        mean /= (double) samples.size();
        total = total / (double) samples.size() - mean * mean;

        for (int h = hz; h < (int) testSampleRate / 2; h += hz)
        {
            const double level = rec.toneLevel (0, 0.0, 1.0, h);
            harmonic += level * level * 0.5;
        }
        return 0.5 * dB (juce::jmax (1.0e-12, total - harmonic) / total);
    }
}

//==============================================================================
class OscModTests : public juce::UnitTest
{
public:
    OscModTests() : juce::UnitTest ("Osc 2 Sync, Ring and FM", "Voice") {}

    void runTest() override
    {
        beginTest ("Off by default; Sync and Ring change nothing while Mix is 0");
        {
            NorthlightProcessor plain, set;
            expect (getValue (plain, ParamID::osc2Sync) < 0.5f && juce::exactlyEqual (getValue (plain, ParamID::osc2Ring), 0.0f)
                    && juce::exactlyEqual (getValue (plain, ParamID::osc2Fm), 0.0f));
            plain.prepareToPlay (testSampleRate, testBlockSize);
            setValue (set, ParamID::osc2Sync, 1.0f);
            setValue (set, ParamID::osc2Ring, 1.0f);
            set.prepareToPlay (testSampleRate, testBlockSize);

            Recorder a { plain }, b { set };
            a.play (0.5, noteOns ({ 48, 52, 55 }));
            b.play (0.5, noteOns ({ 48, 52, 55 }));
            expect (a.samples == b.samples && a.right.samples == b.right.samples, "the output changed");
        }

        beginTest ("Sync: Osc 2 keeps Osc 1's pitch, whatever it is tuned to");
        {
            for (int wave : { (int) Waveform::sine, (int) Waveform::saw, (int) Waveform::square, (int) Waveform::triangle, (int) Waveform::pulse })
            {
                // Osc 2 a fifth up: on its own at 659.26 Hz; synced, only multiples of 440 Hz
                for (bool sync : { false, true })
                {
                    OscModSettings s;
                    s.wave2 = wave;
                    s.semi  = 7.0f;
                    s.sync  = sync;
                    NorthlightProcessor processor;
                    apply (processor, s);
                    Recorder rec { processor };
                    rec.play (1.2, noteOns ({ 69 }));

                    const double own   = rec.toneLevel (0, 0.2, 1.2, 440.0 * std::exp2 (7.0 / 12.0));
                    const double osc1s = rec.toneLevel (0, 0.2, 1.2, 440.0);
                    expect (sync ? osc1s > 30.0 * own : own > 30.0 * osc1s,
                            Waveform::names[wave] + (sync ? " synced" : " free") + ": 440 Hz " + juce::String (osc1s) + ", 659 Hz " + juce::String (own));
                }
            }
        }

        beginTest ("Sync: the restart is band-limited, also on high notes");
        {
            for (int wave : { (int) Waveform::sine, (int) Waveform::saw, (int) Waveform::square, (int) Waveform::triangle, (int) Waveform::pulse })
                for (int hz : { 441, 1661 })
                {
                    const double increment = hz / testSampleRate, ratio = 2.37;
                    Oscillator leader, smooth;
                    std::vector<float> out, plain;
                    double naivePhase = 0.0;

                    for (int i = 0; i < seconds (1.0); ++i)
                    {
                        const double restart = leader.getTimeToNextCycle (increment);
                        // The same wave restarted without any smoothing, for comparison
                        Oscillator naive;
                        naive.reset (naivePhase);
                        plain.push_back ((float) naive.getSample (wave, 1.0e-9, 0.3));
                        naivePhase = restart >= 0.0 ? (1.0 - restart) * increment * ratio : std::fmod (naivePhase + increment * ratio, 1.0);

                        out.push_back ((float) smooth.getSyncedSampleAndAdvance (wave, increment * ratio, 0.3, restart));
                        leader.advance (increment);
                    }

                    const double before = inharmonicLevel (plain, hz), after = inharmonicLevel (out, hz);
                    logMessage ("    " + Waveform::names[wave] + " at " + juce::String (hz) + " Hz: aliasing " + juce::String (after, 1)
                                + " dB (unsmoothed " + juce::String (before, 1) + " dB)");
                    expectLessThan (after, before - 6.0, Waveform::names[wave] + " at " + juce::String (hz) + " Hz");
                    expectLessThan (after, hz < 1000 ? -30.0 : -20.0, Waveform::names[wave] + " at " + juce::String (hz) + " Hz");
                }
        }

        beginTest ("Sync with both oscillators at the same pitch: the plain waveform");
        {
            for (int wave : { (int) Waveform::saw, (int) Waveform::square, (int) Waveform::triangle })
            {
                const double increment = 440.0 / testSampleRate;
                Oscillator leader, synced, plain;
                double largest = 0.0;
                for (int i = 0; i < 5000; ++i)
                {
                    const double a = synced.getSyncedSampleAndAdvance (wave, increment, 0.5, leader.getTimeToNextCycle (increment));
                    const double b = plain.getSample (wave, increment, 0.5);
                    if (i > 0)   // the plain one smooths the note's very first sample as if the wave had been running
                        largest = juce::jmax (largest, std::abs (a - b));
                    leader.advance (increment);
                    plain.advance (increment);
                }
                expectLessThan (largest, 1.0e-6, Waveform::names[wave]);
            }
        }

        beginTest ("Ring: the sum and the difference of the two pitches, and at 50 % both kinds");
        {
            OscModSettings s;
            s.semi = 7.0f;
            s.ring = 1.0f;
            const double f1 = 440.0, f2 = 440.0 * std::exp2 (7.0 / 12.0);

            NorthlightProcessor full, half, clean;
            apply (full, s);
            s.ring = 0.5f;
            apply (half, s);
            s.ring = 0.0f;
            apply (clean, s);
            Recorder a { full }, b { half }, c { clean };
            for (auto* rec : { &a, &b, &c })
                rec->play (1.2, noteOns ({ 69 }));

            const double reference = c.toneLevel (0, 0.2, 1.2, f2);
            expectWithinAbsoluteError (a.toneLevel (0, 0.2, 1.2, f2 - f1) / reference, 0.5, 0.01, "difference");
            expectWithinAbsoluteError (a.toneLevel (0, 0.2, 1.2, f1 + f2) / reference, 0.5, 0.01, "sum");
            expectLessThan (a.toneLevel (0, 0.2, 1.2, f1) / reference, 0.01, "Osc 1 itself is gone");
            expectLessThan (a.toneLevel (0, 0.2, 1.2, f2) / reference, 0.01, "Osc 2 itself is gone");
            expectWithinAbsoluteError (b.toneLevel (0, 0.2, 1.2, f2) / reference, 0.5, 0.01, "50 %: half of Osc 2 left");
            expectWithinAbsoluteError (b.toneLevel (0, 0.2, 1.2, f1 + f2) / reference, 0.25, 0.01, "50 %: half the ring modulation");
        }

        beginTest ("FM: the sidebands of textbook FM, and the note stays in tune");
        {
            OscModSettings s;
            s.mix  = 0.0f;   // only Osc 1 is heard
            s.semi = 7.0f;
            NorthlightProcessor clean, fm;
            apply (clean, s);
            s.fm = 0.5f;     // a quarter of the full range: index 2 pi / 4 = 1.571
            apply (fm, s);
            Recorder a { clean }, b { fm };
            a.play (1.2, noteOns ({ 69 }));
            b.play (1.2, noteOns ({ 69 }));

            const double f1 = 440.0, f2 = 440.0 * std::exp2 (7.0 / 12.0), reference = a.toneLevel (0, 0.2, 1.2, f1);
            expectWithinAbsoluteError (b.toneLevel (0, 0.2, 1.2, f1) / reference,          0.472, 0.01, "carrier (Bessel J0)");
            expectWithinAbsoluteError (b.toneLevel (0, 0.2, 1.2, f1 + f2) / reference,     0.567, 0.01, "first sideband (J1)");
            expectWithinAbsoluteError (b.toneLevel (0, 0.2, 1.2, f2 - f1) / reference,     0.567, 0.01, "first sideband below (J1)");
            expectWithinAbsoluteError (b.toneLevel (0, 0.2, 1.2, f1 + 2 * f2) / reference, 0.250, 0.01, "second sideband (J2)");
        }

        beginTest ("Sync and FM together, at full: still exactly Osc 1's pitch");
        {
            for (int wave : { (int) Waveform::sine, (int) Waveform::saw, (int) Waveform::pulse })
                for (float fmAmount : { 0.5f, 1.0f })
                {
                    OscModSettings s;
                    s.wave1 = Waveform::sine;
                    s.wave2 = wave;
                    s.semi  = 7.0f;
                    s.octave = 1.0f;
                    s.mix   = 0.5f;
                    s.fm    = fmAmount;
                    s.sync  = true;
                    NorthlightProcessor processor;
                    apply (processor, s);
                    Recorder rec { processor };
                    const int start = rec.play (0.3, noteOns ({ 45 }));   // 110 Hz
                    rec.play (1.0);
                    std::vector<float> steady (rec.samples.begin() + start + seconds (0.3), rec.samples.begin() + start + seconds (1.3));
                    const double other = inharmonicLevel (steady, 110);
                    logMessage ("    " + Waveform::names[wave] + ", FM " + juce::String (fmAmount * 100.0f, 0) + " %: anything but multiples of 110 Hz " + juce::String (other, 1) + " dB");
                    expectLessThan (other, -30.0);
                }
        }

        beginTest ("No constant offset: equal squares ring modulated, a synced saw, FM at the same pitch");
        {
            for (int test = 0; test < 3; ++test)
            {
                OscModSettings s;
                s.wave1 = test == 0 ? Waveform::square : Waveform::sine;
                s.wave2 = test == 0 ? Waveform::square : Waveform::saw;
                s.ring  = test == 0 ? 1.0f : 0.0f;
                s.sync  = test == 1;
                s.semi  = test == 1 ? 7.0f : 0.0f;
                s.fm    = test == 2 ? 0.7f : 0.0f;
                s.mix   = test == 2 ? 0.0f : 1.0f;
                NorthlightProcessor processor;
                apply (processor, s);
                Recorder rec { processor };
                rec.play (1.5, noteOns ({ 57 }));
                double mean = 0.0;
                for (int i = seconds (0.5); i < seconds (1.5); ++i)
                    mean += rec.samples[(size_t) i];
                expectLessThan (std::abs (mean / seconds (1.0)), 0.002, "test " + juce::String (test));
            }
        }

        beginTest ("Turning the knobs during a note doesn't click, and switching Sync stays in bounds");
        {
            for (auto* id : { ParamID::osc2Ring, ParamID::osc2Fm })
            {
                OscModSettings s;
                NorthlightProcessor processor;
                apply (processor, s);
                Recorder rec { processor };
                rec.play (0.3, noteOns ({ 57 }));
                setValue (processor, id, id == ParamID::osc2Fm ? 0.4f : 1.0f);
                const int change = rec.play (0.3);
                const int back = (setValue (processor, id, 0.0f), rec.play (0.3));
                const float steady = juce::jmax (rec.largestStep (change, 0.1, 0.3), rec.largestStep (0, 0.1, 0.3));
                expectLessThan (rec.largestStep (change, 0.0, 0.05), steady * 1.2f, juce::String (id) + " up");
                expectLessThan (rec.largestStep (back, 0.0, 0.05), steady * 1.2f, juce::String (id) + " down");
            }

            OscModSettings s;
            s.wave2 = Waveform::saw;
            s.semi  = 7.0f;
            NorthlightProcessor processor;
            apply (processor, s);
            Recorder rec { processor };
            rec.play (0.3, noteOns ({ 57 }));
            const float normal = rec.peak (0, 0.1, 0.3);
            for (int i = 0; i < 20; ++i)
            {
                setValue (processor, ParamID::osc2Sync, i % 2 == 0 ? 1.0f : 0.0f);
                const int start = rec.play (0.031);
                expectLessThan (rec.peak (start, 0.0, 0.031), normal * 1.5f);
            }
        }

        beginTest ("Everything at once, lowest to highest note, any waveforms: finite and bounded");
        {
            for (int wave1 = 0; wave1 < Waveform::count; ++wave1)
                for (int wave2 = 0; wave2 < Waveform::count; ++wave2)
                {
                    OscModSettings s { wave1, wave2, 0.5f, 0.5f, 1.0f, true, 2.0f, 12.0f };
                    NorthlightProcessor processor;
                    apply (processor, s);
                    for (int note : { 0, 60, 127 })
                    {
                        const auto stats = render (processor, seconds (0.1), noteOns ({ note }, 127));
                        render (processor, seconds (0.5), noteOffs ({ note }));
                        expect (stats.allFinite && stats.peak < 1.5f, Waveform::names[wave1] + " / " + Waveform::names[wave2] + ", note "
                                                                      + juce::String (note) + ": peak " + juce::String (stats.peak));
                    }
                }
        }
    }
};

static OscModTests oscModTests;
