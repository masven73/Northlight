#pragma once

#include <juce_core/juce_core.h>
#include "Parameters.h"

//==============================================================================
// One oscillator: a phase that runs from 0 to 1 once per cycle, turned into a waveform.
// Saw, square, pulse and triangle are band-limited (PolyBLEP/PolyBLAMP), so they
// don't alias ("sound digital") at high notes.
class Oscillator
{
public:
    // Back to the start of a cycle, or to a given point in it (0..1): unison copies start at different points
    void reset (double startPhase = 0.0) noexcept { phase = startPhase; }

    // Unison copies playing Noise each need their own noise, or they'd add up to one louder noise
    void setNoiseSeed (juce::int64 seed) noexcept { random.setSeed (seed); }

    // Output at the current phase, -1..+1.
    //   shape      : a Waveform::Type
    //   increment  : frequency / sample rate (how far the phase moves per sample)
    //   pulseWidth : 0..1 of a cycle, only used by Pulse
    double getSample (int shape, double increment, double pulseWidth)
    {
        const double p = phase, dt = increment;

        switch (shape)
        {
            case Waveform::sine:
                return std::sin (juce::MathConstants<double>::twoPi * p);

            case Waveform::saw:
                return 2.0 * p - 1.0 - polyBlep (p, dt);

            case Waveform::square:
            {
                double v = p < 0.5 ? 1.0 : -1.0;
                v += polyBlep (p, dt);
                v -= polyBlep (std::fmod (p + 0.5, 1.0), dt);
                return v;
            }

            case Waveform::triangle:
            {
                // Shifted by 3/4 cycle so it starts at 0 going up, like the sine.
                // Peak at q = 0, valley at q = 0.5; the slope changes by 8 per cycle at each corner.
                const double q = std::fmod (p + 0.75, 1.0);
                double v = 4.0 * std::abs (q - 0.5) - 1.0;
                v += 8.0 * dt * (polyBlamp (std::fmod (q + 0.5, 1.0), dt) - polyBlamp (q, dt));
                return v;
            }

            case Waveform::pulse:
            {
                // High for the first 'pulseWidth' of each cycle. Subtracting the average
                // keeps narrow pulses centred around 0 (no DC offset).
                const double pw = pulseWidth;
                double v = p < pw ? 1.0 : -1.0;
                v += polyBlep (p, dt);
                v -= polyBlep (std::fmod (p + 1.0 - pw, 1.0), dt);
                return v - (2.0 * pw - 1.0);
            }

            default: // noise: no pitch, the filter and envelopes shape it
                return random.nextFloat() * 2.0f - 1.0f;
        }
    }

    // Moves to the next sample. Separate from getSample, so an oscillator that isn't
    // heard can keep running cheaply (and come in without a click).
    void advance (double increment) noexcept
    {
        phase += increment;
        phase -= std::floor (phase);   // can step more than one cycle at very high pitches
    }

private:
    // PolyBLEP: smooths the jumps in saw/square/pulse
    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt;               return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return t * t + t + t + 1.0; }
        return 0.0;
    }

    // PolyBLAMP: the same idea for corners (triangle). Integral of the polyBLEP correction.
    static double polyBlamp (double t, double dt)
    {
        if (t < dt)       { const double v = 1.0 - t / dt;           return v * v * v / 6.0; }
        if (t > 1.0 - dt) { const double v = 1.0 - (1.0 - t) / dt;   return v * v * v / 6.0; }
        return 0.0;
    }

    double phase = 0.0;
    juce::Random random;   // for the noise waveform
};
