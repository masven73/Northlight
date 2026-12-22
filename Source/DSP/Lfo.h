#pragma once

#include <juce_core/juce_core.h>
#include "Parameters.h"

//==============================================================================
// Low-frequency oscillator, -1..+1. Lightly smoothed (~4 ms), which takes the click
// out of the jumps in Square, the Saws and Random without rounding off their shape.
class Lfo
{
public:
    void prepare (double sampleRate)
    {
        smoothCoeff = 1.0 - std::exp (-1.0 / (0.004 * sampleRate));
    }

    void setShape (int newShape) noexcept { shape = newShape; }   // a LfoShape::Type

    // Starts from the beginning of the cycle (sine and triangle start at 0 going up)
    void reset()
    {
        phase       = 0.0;
        randomValue = random.nextFloat() * 2.0f - 1.0f;
        smoothed    = rawSample();
    }

    // Value for this sample, then moves on. increment = rate / sample rate.
    double getNextSample (double increment)
    {
        smoothed += (rawSample() - smoothed) * smoothCoeff;

        phase += increment;
        if (phase >= 1.0)
        {
            phase -= 1.0;
            randomValue = random.nextFloat() * 2.0f - 1.0f;   // Random: new value each cycle
        }

        return smoothed;
    }

private:
    double rawSample() const
    {
        switch (shape)
        {
            case LfoShape::sine:     return std::sin (juce::MathConstants<double>::twoPi * phase);
            case LfoShape::triangle: return 4.0 * std::abs (std::fmod (phase + 0.75, 1.0) - 0.5) - 1.0;
            case LfoShape::saw:      return 2.0 * phase - 1.0;
            case LfoShape::sawDown:  return 1.0 - 2.0 * phase;
            case LfoShape::square:   return phase < 0.5 ? 1.0 : -1.0;
            default:                 return randomValue;
        }
    }

    int    shape       = LfoShape::sine;
    double phase       = 0.0;
    double randomValue = 0.0;   // current step of the Random shape
    double smoothed    = 0.0;
    double smoothCoeff = 1.0;
    juce::Random random;
};
