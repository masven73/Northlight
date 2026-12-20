#pragma once

#include "DSP/Svf.h"

//==============================================================================
// The filter path of one oscillator signal in a voice: drive (soft saturation) into the filter, 12 or 24 dB.
// Each unison copy has one, and so has the sub-oscillator. The coefficients are set elsewhere and can be shared
// by several paths at the same cutoff (tan() is the expensive part).
class VoiceFilter
{
public:
    // Both stages' coefficients for one cutoff. 24 dB: the second stage has a flat response (Q 0.707) at the same
    // cutoff, so Resonance stays the first stage's.
    struct Coefficients
    {
        SvfCoefficients stage1, stage2;

        void set (double cutoffHz, double sampleRate, float resonance) noexcept
        {
            stage1.set (cutoffHz, sampleRate, resonance);
            stage2.set (stage1.g, secondStageR2);
        }
    };

    // The settings shared by every path in a voice, per sample
    struct Settings
    {
        Svf::Type type = Svf::Type::lowPass;
        bool  bandPass = false;   // the filter type is Band-pass (its second stage needs a level correction)
        float slope    = 0.0f;    // 0 = 12 dB, 1 = 24 dB, in between while Slope crossfades
        float drive    = 0.0f;    // 0..1
    };

    void reset() noexcept
    {
        stage1.reset();
        stage2.reset();
    }

    float process (float input, const Coefficients& c, const Settings& s) noexcept
    {
        if (s.drive > 0.0f)
            input = saturate (input, s.drive);

        // Stage 2 always runs, so switching Slope crossfades without a click
        const float out1 = stage1.process (input, c.stage1, s.type);
        float out2 = stage2.process (out1, c.stage2, s.type);
        if (s.bandPass)
            out2 *= secondStageBandGain;

        return out1 + s.slope * (out2 - out1);
    }

    // Drive: soft saturation, tanh (g x) / tanh (g). As g goes to 0 this becomes x itself, so the knob fades in
    // from a clean signal; a full-level peak (x = 1) stays at 1 whatever the drive, so it thickens rather than boosts.
    static float saturate (float x, float drive)
    {
        const float g = drive * maxDriveGain;
        return g < 1.0e-3f ? x : std::tanh (g * x) / std::tanh (g);
    }

private:
    static constexpr float maxDriveGain = 8.0f;   // Drive at 100 %: about +18 dB into the tanh curve

    static constexpr float secondStageQ  = juce::MathConstants<float>::sqrt2 * 0.5f;
    static constexpr float secondStageR2 = static_cast<float> (1.0 / secondStageQ);

    // The second stage's band-pass is scaled to 0 dB at the cutoff, so Band-pass keeps its level at either slope
    static constexpr float secondStageBandGain = juce::MathConstants<float>::sqrt2;

    Svf stage1, stage2;
};
