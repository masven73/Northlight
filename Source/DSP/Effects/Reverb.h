#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

//==============================================================================
// Stereo reverb, built on juce::Reverb (the classic Freeverb design: parallel comb filters
// into all-pass filters, with slightly different lengths left and right for width).
// The reverb's level is compensated for room size, so Mix gives about the same amount of reverb
// whatever the Size (Freeverb on its own gets about 10 dB louder from the smallest to the largest room).
//
// Call prepare() before use; process() is real-time safe (no allocation).
class Reverb
{
public:
    Reverb() = default;

    void prepare (double sampleRate);
    void reset();

    //   size    : 0..1, room size (how long it rings)
    //   damping : 0..1, how quickly the high frequencies die away (higher = darker)
    //   mix     : 0 = off, 0.5 = full dry + full reverb, 1 = reverb only
    void setParameters (float size, float damping, float mix);

    // In place: stereo on two channels, mono on one
    void process (juce::AudioBuffer<float>& buffer);

    // How long the reverb takes to fade below -60 dB after the input stops
    static double getTailSeconds (float size);

private:
    static juce::Reverb::Parameters makeParameters (float size, float damping, float mix);

    juce::Reverb reverb;
    juce::Reverb::Parameters parameters = makeParameters (0.5f, 0.5f, 0.0f);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Reverb)
};
