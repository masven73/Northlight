#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

//==============================================================================
// A TPT state-variable filter stage: the same math as juce::dsp::StateVariableTPTFilter (Zavalishin's topology),
// split so that several filters can share one set of coefficients. Each unison copy has its own filter state,
// and copies at the same cutoff share the coefficients: tan() is the expensive part.
struct SvfCoefficients
{
    float g = 0.0f, R2 = 1.0f, h = 1.0f;

    // cutoff in Hz (below half the sample rate), resonance = Q (0.707 = flat)
    void set (double cutoffHz, double sampleRate, float resonance) noexcept
    {
        g  = static_cast<float> (std::tan (juce::MathConstants<double>::pi * cutoffHz / sampleRate));
        R2 = static_cast<float> (1.0 / resonance);
        h  = static_cast<float> (1.0 / (1.0 + R2 * g + g * g));
    }

    // Same cutoff as another stage (its g), with a different resonance (as 1/Q)
    void set (float sharedG, float newR2) noexcept
    {
        g  = sharedG;
        R2 = newR2;
        h  = static_cast<float> (1.0 / (1.0 + R2 * g + g * g));
    }
};

class Svf
{
public:
    enum class Type { lowPass, bandPass, highPass };

    void reset() noexcept { s1 = s2 = 0.0f; }

    float process (float input, const SvfCoefficients& c, Type type) noexcept
    {
        const float yHP = c.h * (input - s1 * (c.g + c.R2) - s2);

        const float yBP = yHP * c.g + s1;
        s1              = yHP * c.g + yBP;

        const float yLP = yBP * c.g + s2;
        s2              = yBP * c.g + yLP;

        return type == Type::lowPass ? yLP : type == Type::bandPass ? yBP : yHP;
    }

private:
    float s1 = 0.0f, s2 = 0.0f;
};
