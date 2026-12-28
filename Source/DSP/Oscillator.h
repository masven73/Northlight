#pragma once

#include <juce_core/juce_core.h>
#include <utility>
#include "Parameters.h"

//==============================================================================
// One oscillator: a phase that runs from 0 to 1 once per cycle, turned into a waveform.
// Saw, square, pulse and triangle are band-limited (PolyBLEP/PolyBLAMP), so they
// don't alias ("sound digital") at high notes.
class Oscillator
{
public:
    // Back to the start of a cycle, or to a given point in it (0..1): unison copies start at different points
    void reset (double startPhase = 0.0) noexcept { phase = startPhase; nextCorrection = 0.0; }

    // Unison copies playing Noise each need their own noise, or they'd add up to one louder noise
    void setNoiseSeed (juce::int64 seed) noexcept { random.setSeed (seed); }

    // Output at the current phase, -1..+1.
    //   shape      : a Waveform::Type
    //   increment  : frequency / sample rate (how far the phase moves per sample)
    //   pulseWidth : 0..1 of a cycle, only used by Pulse
    double getSample (int shape, double increment, double pulseWidth)
    {
        return getSampleAt (phase, shape, increment, pulseWidth);
    }

    // The same, but read 'phaseOffset' cycles away from the current phase: phase modulation (FM). The phase itself
    // isn't touched, so the pitch stays exact. 'increment' is how far the offset phase moves per sample, any direction.
    double getSampleWithOffset (int shape, double phaseOffset, double increment, double pulseWidth)
    {
        const double p = phase + phaseOffset;
        return getSampleAt (p - std::floor (p), shape, juce::jmin (0.5, std::abs (increment)), pulseWidth);
    }

    // This oscillator as an FM modulator: how far it pushes the other oscillator's phase (a sine: -1..+1), and how fast
    // that push changes, per cycle of this one. It is the integral of the waveform, so pushing the phase by it is the
    // same as modulating the frequency by the waveform itself, as on an analog synth. Not for Noise (it has no cycle).
    struct Modulation { double push, slope; };
    Modulation getModulation (int shape, double pulseWidth) const noexcept
    {
        constexpr double twoPi = juce::MathConstants<double>::twoPi;
        return { twoPi * plainIntegral (shape, phase, pulseWidth), twoPi * plainValue (shape, phase, pulseWidth) };
    }

    // When this oscillator starts its next cycle, in samples from now (0..1), or -1 if not before the next sample
    double getTimeToNextCycle (double increment) const noexcept
    {
        return phase + increment >= 1.0 ? (1.0 - phase) / increment : -1.0;
    }

    // Hard sync: output at the current phase, and the step to the next sample (don't call advance() too). The oscillator
    // starts its cycle over 'restartTime' samples from now (0..1, from the leading oscillator's getTimeToNextCycle();
    // -1: no restart). The restart's jump, whatever its size, is band-limited like the waveform's own.
    double getSyncedSampleAndAdvance (int shape, double increment, double pulseWidth, double restartTime)
    {
        if (shape == Waveform::noise || increment >= 1.0)   // nothing to restart, or too high to be heard
        {
            const double v = shape == Waveform::noise ? getSample (shape, increment, pulseWidth) : plainValue (shape, phase, pulseWidth);
            advance (increment);
            return v;
        }

        double out = plainValue (shape, phase, pulseWidth) + std::exchange (nextCorrection, 0.0);
        const bool   restarts = restartTime >= 0.0;
        const double end      = restarts ? restartTime : 1.0;

        smoothEdges (out, shape, phase, 0.0, end, increment, pulseWidth);

        if (! restarts)
        {
            phase += increment;
            phase -= std::floor (phase);
            return out;
        }

        double before = phase + increment * end;   // where the cycle is cut off
        before -= std::floor (before);
        smoothEdge (out, end, plainValue (shape, 0.0, pulseWidth) - plainValue (shape, before, pulseWidth),
                    (plainSlope (shape, 0.0) - plainSlope (shape, before)) * increment);
        smoothEdges (out, shape, 0.0, end, 1.0, increment, pulseWidth);

        phase = increment * (1.0 - end);
        phase -= std::floor (phase);
        return out;
    }

    // Moves to the next sample. Separate from getSample, so an oscillator that isn't
    // heard can keep running cheaply (and come in without a click).
    void advance (double increment) noexcept
    {
        phase += increment;
        phase -= std::floor (phase);   // can step more than one cycle at very high pitches
        nextCorrection = 0.0;
    }

private:
    double getSampleAt (double p, int shape, double dt, double pulseWidth)
    {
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

    // The waveforms without smoothing (p: 0..1), what they rise per cycle, and their integral over the cycle so far,
    // shifted to an average of 0
    static double plainValue (int shape, double p, double pw) noexcept
    {
        switch (shape)
        {
            case Waveform::sine:     return std::sin (juce::MathConstants<double>::twoPi * p);
            case Waveform::saw:      return 2.0 * p - 1.0;
            case Waveform::square:   return p < 0.5 ? 1.0 : -1.0;
            case Waveform::triangle: return p < 0.25 ? 4.0 * p : p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0;
            case Waveform::pulse:    return (p < pw ? 1.0 : -1.0) - (2.0 * pw - 1.0);
            default:                 return 0.0;
        }
    }

    static double plainSlope (int shape, double p) noexcept
    {
        switch (shape)
        {
            case Waveform::sine:     return juce::MathConstants<double>::twoPi * std::cos (juce::MathConstants<double>::twoPi * p);
            case Waveform::saw:      return 2.0;
            case Waveform::triangle: return p < 0.25 || p >= 0.75 ? 4.0 : -4.0;
            default:                 return 0.0;
        }
    }

    static double plainIntegral (int shape, double p, double pw) noexcept
    {
        switch (shape)
        {
            case Waveform::sine:     return -std::cos (juce::MathConstants<double>::twoPi * p) / juce::MathConstants<double>::twoPi;
            case Waveform::saw:      return p * p - p + 1.0 / 6.0;
            case Waveform::square:   return (p < 0.5 ? p : 1.0 - p) - 0.25;
            case Waveform::triangle: return (p < 0.25 ? 2.0 * p * p : p < 0.75 ? 0.25 - 2.0 * (p - 0.5) * (p - 0.5) : 2.0 * (1.0 - p) * (1.0 - p)) - 0.125;
            case Waveform::pulse:    return 2.0 * (p < pw ? (1.0 - pw) * p : pw * (1.0 - p)) - pw * (1.0 - pw);
            default:                 return 0.0;
        }
    }

    // One edge 'time' samples from now (0..1): a jump and/or a change of slope (per sample). Smoothed over the samples on
    // both sides, like polyBlep and polyBlamp: this one now, the next one through nextCorrection.
    void smoothEdge (double& out, double time, double jump, double slopeChange) noexcept
    {
        const double b = 1.0 - time, a = time;
        out            += jump * 0.5 * b * b + slopeChange * b * b * b / 6.0;
        nextCorrection += slopeChange * a * a * a / 6.0 - jump * 0.5 * a * a;
    }

    // The waveform's own edges between 'from' and 'to' (samples from now), starting at phase p
    void smoothEdges (double& out, int shape, double p, double from, double to, double increment, double pw) noexcept
    {
        struct Edge { double phase, jump, slopeChange; };
        Edge edges[2] {};
        int numEdges = 0;

        switch (shape)
        {
            case Waveform::saw:      edges[0] = { 1.0, -2.0, 0.0 };                                             numEdges = 1; break;
            case Waveform::square:   edges[0] = { 0.5, -2.0, 0.0 };   edges[1] = { 1.0, 2.0, 0.0 };             numEdges = 2; break;
            case Waveform::pulse:    edges[0] = { pw,  -2.0, 0.0 };   edges[1] = { 1.0, 2.0, 0.0 };             numEdges = 2; break;
            case Waveform::triangle: edges[0] = { 0.25, 0.0, -8.0 };  edges[1] = { 0.75, 0.0, 8.0 };            numEdges = 2; break;
            default: return;
        }

        const double last = p + (to - from) * increment;   // less than two cycles: increment is below 1

        for (int cycle = 0; cycle < 2; ++cycle)
            for (int e = 0; e < numEdges; ++e)
            {
                const double at = cycle + edges[e].phase;
                if (at > p && at <= last)
                    smoothEdge (out, from + (at - p) / increment, edges[e].jump, edges[e].slopeChange * increment);
            }
    }

    double phase = 0.0;
    double nextCorrection = 0.0;   // hard sync: what the last edge still adds to the next sample
    juce::Random random;   // for the noise waveform
};
