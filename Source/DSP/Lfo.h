#pragma once

#include <juce_core/juce_core.h>
#include "Parameters.h"

//==============================================================================
// Low-frequency oscillator, -1..+1. Lightly smoothed (~4 ms), which takes the click
// out of the jumps in Square, the Saws and Random without rounding off their shape.
//
// It either runs by itself from reset(), or follows a clock shared by all voices (startAt() and follow(), see
// LfoClock). Then the random shapes take their values from the cycle's number, so every voice gets the same ones.
class Lfo
{
public:
    explicit Lfo (int randomSeed = 0) : seed (randomSeed) {}   // the seed is only for following a clock

    void prepare (double sampleRate)
    {
        smoothCoeff = 1.0 - std::exp (-1.0 / (0.004 * sampleRate));
    }

    void setShape (int newShape) noexcept { shape = newShape; }   // a LfoShape::Type

    // Starts from the beginning of the cycle (sine and triangle start at 0 going up)
    void reset()
    {
        following   = false;
        phase       = 0.0;
        randomValue = random.nextFloat() * 2.0f - 1.0f;
        nextRandom  = random.nextFloat() * 2.0f - 1.0f;
        smoothed    = rawSample();
    }

    // Moves to the clock's position (in cycles). Call at the start of every block: from then on it follows the clock.
    void follow (double position)
    {
        const auto whole = std::floor (position);
        following = true;
        phase     = position - whole;
        setCycle ((juce::int64) whole);
    }

    // The same for a note that starts now: no smoothing from where the last note left off
    void startAt (double position)
    {
        follow (position);
        smoothed = rawSample();
    }

    // Runs on by itself from where it is
    void stopFollowing() noexcept { following = false; }

    // Value for this sample, then moves on. increment = rate / sample rate.
    double getNextSample (double increment)
    {
        smoothed += (rawSample() - smoothed) * smoothCoeff;

        phase += increment;
        if (phase >= 1.0)
        {
            phase -= 1.0;

            if (following)
            {
                setCycle (cycle + 1);
            }
            else   // a new random value each cycle
            {
                randomValue = nextRandom;
                nextRandom  = random.nextFloat() * 2.0f - 1.0f;
            }
        }

        return smoothed;
    }

private:
    void setCycle (juce::int64 newCycle) noexcept
    {
        cycle       = newCycle;
        randomValue = getRandomOfCycle (cycle);
        nextRandom  = getRandomOfCycle (cycle + 1);
    }

    // A fixed random value, -1..+1, for each cycle (the SplitMix64 mixing steps)
    double getRandomOfCycle (juce::int64 index) const noexcept
    {
        auto x = ((juce::uint64) index + ((juce::uint64) seed << 40) + 1) * 0x9e3779b97f4a7c15ull;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
        x ^= x >> 31;
        return (double) (x >> 11) / 4503599627370496.0 - 1.0;   // 53 bits / 2^52: 0..2
    }

    double rawSample() const
    {
        switch (shape)
        {
            case LfoShape::sine:     return std::sin (juce::MathConstants<double>::twoPi * phase);
            case LfoShape::triangle: return 4.0 * std::abs (std::fmod (phase + 0.75, 1.0) - 0.5) - 1.0;
            case LfoShape::saw:      return 2.0 * phase - 1.0;
            case LfoShape::sawDown:  return 1.0 - 2.0 * phase;
            case LfoShape::square:   return phase < 0.5 ? 1.0 : -1.0;

            // Glides from one random value to the next, without corners
            case LfoShape::smoothRandom:
                return randomValue + (nextRandom - randomValue) * (0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * phase));

            default:                 return randomValue;
        }
    }

    int    shape       = LfoShape::sine;
    double phase       = 0.0;
    double randomValue = 0.0;   // this cycle's value for the random shapes
    double nextRandom  = 0.0;   // and the next one's
    double smoothed    = 0.0;
    double smoothCoeff = 1.0;
    juce::Random random;

    const int   seed;
    bool        following = false;
    juce::int64 cycle     = 0;   // the clock's cycle number, while following
};
