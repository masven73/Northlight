#include "DSP/Effects/Reverb.h"

namespace
{
    // juce::Reverb scales its levels internally (dry x2, wet x3), so these give unity dry
    // at full level and a wet level about as loud as the dry signal
    constexpr float fullDryLevel = 0.5f;
    constexpr float fullWetLevel = 0.33f;

    // From juce::Reverb: comb feedback = size * 0.28 + 0.7; the longest comb is about 37 ms
    constexpr double combFeedbackScale  = 0.28;
    constexpr double combFeedbackOffset = 0.7;
    constexpr double longestCombSeconds = (1617.0 + 23.0) / 44100.0;

    // How much louder juce::Reverb's output gets with room size, in dB relative to Size 50 %, for Size
    // 0, 0.1, ... 1. Measured with a held chord of saws (a synth-like spectrum); Damping changes it by
    // less than 1 dB, so it isn't taken into account.
    constexpr float sizeLoudnessDb[] = { -3.0f, -2.6f, -2.0f, -1.5f, -0.8f, 0.0f, 0.9f, 1.9f, 3.2f, 4.7f, 6.6f };

    // Level compensation: bigger rooms don't come out louder, smaller ones not quieter.
    // Exactly 1 at Size 50 % (the default), so that sounds the same as in 1.0.0.
    float sizeCompensation (float size)
    {
        const float position = juce::jlimit (0.0f, 1.0f, size) * 10.0f;
        const int   index    = juce::jmin (9, (int) position);
        const float db       = juce::jmap (position - (float) index, sizeLoudnessDb[index], sizeLoudnessDb[index + 1]);
        return juce::exactlyEqual (db, 0.0f) ? 1.0f : juce::Decibels::decibelsToGain (-db);
    }
}

juce::Reverb::Parameters Reverb::makeParameters (float size, float damping, float mix)
{
    juce::Reverb::Parameters p;
    p.roomSize   = juce::jlimit (0.0f, 1.0f, size);
    p.damping    = juce::jlimit (0.0f, 1.0f, damping);
    p.width      = 1.0f;
    p.freezeMode = 0.0f;

    // Same mix law as the delay: dry stays full up to 50 %, the reverb reaches full level at 50 %
    p.dryLevel = fullDryLevel * juce::jmin (1.0f, 2.0f * (1.0f - mix));
    p.wetLevel = fullWetLevel * juce::jmin (1.0f, 2.0f * mix) * sizeCompensation (p.roomSize);
    return p;
}

void Reverb::prepare (double sampleRate)
{
    // Parameters first: setSampleRate() then starts the level smoothing at them, not at JUCE's defaults
    reverb.setParameters (parameters);
    reverb.setSampleRate (sampleRate);
    reset();
}

void Reverb::reset()
{
    reverb.reset();
}

void Reverb::setParameters (float size, float damping, float mix)
{
    const auto p = makeParameters (size, damping, mix);

    if (! juce::exactlyEqual (p.roomSize, parameters.roomSize) || ! juce::exactlyEqual (p.damping, parameters.damping)
        || ! juce::exactlyEqual (p.dryLevel, parameters.dryLevel) || ! juce::exactlyEqual (p.wetLevel, parameters.wetLevel))
    {
        parameters = p;
        reverb.setParameters (parameters);   // juce::Reverb smooths the change itself
    }
}

void Reverb::process (juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumChannels() >= 2)
        reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples());
    else
        reverb.processMono (buffer.getWritePointer (0), buffer.getNumSamples());
}

double Reverb::getTailSeconds (float size)
{
    // The lowest frequencies decay slowest: at the comb feedback per pass, count passes to -60 dB
    const double feedback = juce::jlimit (0.0f, 1.0f, size) * combFeedbackScale + combFeedbackOffset;
    const double passes   = std::log (0.001) / std::log (feedback);
    return passes * longestCombSeconds + 0.1;   // + the all-pass filters
}
