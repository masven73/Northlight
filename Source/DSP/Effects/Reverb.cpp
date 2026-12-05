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
    p.wetLevel = fullWetLevel * juce::jmin (1.0f, 2.0f * mix);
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

    if (p.roomSize != parameters.roomSize || p.damping != parameters.damping
        || p.dryLevel != parameters.dryLevel || p.wetLevel != parameters.wetLevel)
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
