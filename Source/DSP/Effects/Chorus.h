#pragma once

#include <juce_dsp/juce_dsp.h>

//==============================================================================
// Stereo chorus: each channel is mixed with a copy of itself delayed by a few milliseconds,
// with the delay time swept by a slow sine LFO. The right channel's LFO runs half a cycle
// behind the left one, so the two sides drift apart: that's what makes a mono synth sound wide.
//
// Modes I, II and I+II are modelled on the Roland Juno-60's chorus (measurements: github.com/pendragon-andyh/Juno60,
// Chorus): the input summed to mono feeds two bucket-brigade-style delays (duller), one per side, swept by one
// triangle LFO at a fixed rate and depth. In I and II the right side's sweep is inverted (one side's delay grows
// while the other's shrinks), which makes them stereo; in I+II (a fast, shallow vibrato) both sides sweep together,
// so its delayed sound is mono. Each side is its dry sound plus its delayed copy. Rate and Depth don't apply there;
// Mix does (0.5 = the original's equal dry/wet blend). Switching between Classic and these crossfades over 30 ms;
// between I/II and I+II the right side's sweep turns around over 50 ms.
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

    // ChorusMode::Type: classic (the knobs above), or one of the fixed modes I, II, I+II
    void setMode (int newMode);

    // In place, on the first two channels (a mono buffer gets chorus without the width)
    void process (juce::AudioBuffer<float>& buffer);

    // Longest delay: how long the chorus keeps sounding after its input stops
    static constexpr double maxDelaySeconds = 0.013;

private:
    static constexpr double centreDelayMs = 7.0;   // delay with the LFO at its middle
    static constexpr double maxSwingMs    = 5.0;   // +/- around the centre at depth 1 (so 2..12 ms)

    struct FixedMode { double rateHz, minDelayMs, maxDelayMs; };
    static FixedMode fixedMode (int mode);

    // One sample of the fixed-mode delays: the left and right delayed copies
    std::array<float, 2> processFixed (float input);


    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delay;
    juce::SmoothedValue<float> smoothedDepth, smoothedMix;   // so turning the knobs doesn't click

    double sampleRate = 44100.0;
    double phase      = 0.0;   // LFO, 0..1
    double rate       = 1.0;   // LFO speed in Hz

    // Fixed modes (I, II, I+II)
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> fixedDelay;
    juce::SmoothedValue<double> smoothedCentreMs, smoothedSwingMs;   // the delay range, glides between modes
    juce::SmoothedValue<double> smoothedRightSweep;                  // -1: right sweeps against the left (I, II), +1: with it (I+II)
    juce::SmoothedValue<float>  smoothedFixedAmount;                 // 0 = classic, 1 = fixed mode (crossfade)
    double fixedPhase = 0.0, fixedRate = 0.513;
    std::array<float, 2> lowPass1 {}, lowPass2 {};                   // the bucket brigades' dull top end, per side
    float  lowPassCoeff = 0.0f;
    int    mode = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chorus)
};
