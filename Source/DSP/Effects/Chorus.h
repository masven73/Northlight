#pragma once

#include <juce_dsp/juce_dsp.h>

//==============================================================================
// Stereo chorus: each channel is mixed with a copy of itself delayed by a few milliseconds,
// with the delay time swept by a slow sine LFO. The right channel's LFO runs half a cycle
// behind the left one, so the two sides drift apart: that's what makes a mono synth sound wide.
//
// Call prepare() before use; process() is real-time safe (no allocation).
class Chorus
{
public:
    Chorus() = default;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    //   rateHz : LFO speed
    //   depth  : 0..1, how far the delay time swings (0 = fixed delay, no movement)
    //   mix    : 0..1, 0 = dry only (off), 0.5 = classic chorus, 1 = delayed signal only
    void setParameters (float rateHz, float depth, float mix);

    // In place, on the first two channels (a mono buffer gets chorus without the width)
    void process (juce::AudioBuffer<float>& buffer);

    // Longest delay: how long the chorus keeps sounding after its input stops
    static constexpr double maxDelaySeconds = 0.013;

private:
    static constexpr double centreDelayMs = 7.0;   // delay with the LFO at its middle
    static constexpr double maxSwingMs    = 5.0;   // +/- around the centre at depth 1 (so 2..12 ms)

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delay;
    juce::SmoothedValue<float> smoothedDepth, smoothedMix;   // so turning the knobs doesn't click

    double sampleRate = 44100.0;
    double phase      = 0.0;   // LFO, 0..1
    double rate       = 1.0;   // LFO speed in Hz

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chorus)
};
