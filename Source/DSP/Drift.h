#pragma once

#include <juce_core/juce_core.h>

//==============================================================================
// The slow, random wander of an analog oscillator's tuning, -1..+1: it glides from one random value to the next, without
// corners, and takes a new time for each. It moves so slowly that reading it once per block is enough.
class Drift
{
public:
    // The same seed always gives the same movement, whatever the block size. It starts somewhere on its way.
    void reset (juce::int64 seed)
    {
        random.setSeed (seed);
        to = nextValue();
        startNextGlide();
        time = length * random.nextDouble();
    }

    void advance (double seconds)
    {
        time += seconds;
        while (time >= length)
        {
            time -= length;
            startNextGlide();
        }
    }

    float getValue() const
    {
        return from + (to - from) * (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * time / length));
    }

private:
    void startNextGlide()
    {
        from   = to;
        to     = nextValue();
        length = shortestGlide + (longestGlide - shortestGlide) * random.nextDouble();
    }

    float nextValue() { return random.nextFloat() * 2.0f - 1.0f; }

    static constexpr double shortestGlide = 1.5, longestGlide = 5.0;   // seconds

    juce::Random random { 0 };
    float  from = 0.0f, to = 0.0f;
    double time = 0.0, length = longestGlide;
};
