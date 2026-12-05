#pragma once

#include <juce_dsp/juce_dsp.h>

//==============================================================================
// Echo with feedback. Each repeat goes through a low-pass filter (Tone), so echoes get
// darker as they fade, like a tape or analog delay.
//
// Modes (DelayMode in Parameters.h):
//   Stereo    : each channel echoes itself. With the synth's mono output, echoes are centred.
//   Ping-Pong : the echoes bounce left, right, left, ...
//
// Call prepare() before use; process() is real-time safe (no allocation).
class Delay
{
public:
    Delay() = default;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    //   mode     : a DelayMode::Type
    //   timeMs   : time between echoes
    //   feedback : 0..0.9, how much of each echo comes back as the next one
    //   toneHz   : low-pass cutoff for the echoes
    //   mix      : 0 = off, 0.5 = full dry + full echoes, 1 = echoes only
    void setParameters (int mode, float timeMs, float feedback, float toneHz, float mix);

    // In place, on the first two channels
    void process (juce::AudioBuffer<float>& buffer);

    // How long the echoes take to fade below -60 dB after the input stops
    static double getTailSeconds (float timeMs, float feedback);

    static constexpr double maxTimeSeconds = 2.0;

private:
    void updateSampleRateDependentValues();

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line;

    // Time is smoothed so turning the knob glides the pitch of the echoes instead of clicking
    juce::SmoothedValue<float> smoothedTime, smoothedFeedback, smoothedMix;

    double sampleRate = 44100.0;
    int    mode       = 0;
    float  timeMs     = 375.0f;
    float  toneHz     = 6000.0f;
    float  toneCoeff  = 1.0f;          // one-pole low-pass coefficient
    float  lowpass[2] = { 0.0f, 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Delay)
};
