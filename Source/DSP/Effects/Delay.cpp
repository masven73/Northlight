#include "DSP/Effects/Delay.h"
#include "Parameters.h"

void Delay::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;

    line.prepare ({ sampleRate, (juce::uint32) maxBlockSize, 2 });
    line.setMaximumDelayInSamples ((int) std::ceil (maxTimeSeconds * sampleRate) + 2);

    smoothedTime.reset (sampleRate, 0.15);
    smoothedFeedback.reset (sampleRate, 0.05);
    smoothedMix.reset (sampleRate, 0.05);

    updateSampleRateDependentValues();
    reset();
}

void Delay::reset()
{
    line.reset();
    lowpass[0] = lowpass[1] = 0.0f;
    smoothedTime.setCurrentAndTargetValue (smoothedTime.getTargetValue());
    smoothedFeedback.setCurrentAndTargetValue (smoothedFeedback.getTargetValue());
    smoothedMix.setCurrentAndTargetValue (smoothedMix.getTargetValue());
}

void Delay::setParameters (int newMode, float newTimeMs, float feedback, float newToneHz, float mix)
{
    mode   = newMode;
    timeMs = newTimeMs;
    toneHz = newToneHz;
    smoothedFeedback.setTargetValue (juce::jlimit (0.0f, 0.95f, feedback));
    smoothedMix.setTargetValue (mix);

    updateSampleRateDependentValues();
}

// Time and Tone depend on the sample rate: worked out here, so setParameters() may come before or after prepare()
void Delay::updateSampleRateDependentValues()
{
    const auto maxSamples = (float) (maxTimeSeconds * sampleRate);
    smoothedTime.setTargetValue (juce::jlimit (1.0f, maxSamples, timeMs * 0.001f * (float) sampleRate));

    const auto cutoff = juce::jlimit (20.0, sampleRate * 0.45, (double) toneHz);
    toneCoeff = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * cutoff / sampleRate));
}

void Delay::process (juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const bool isStereo  = buffer.getNumChannels() >= 2;
    const bool pingPong  = isStereo && mode == DelayMode::pingPong;

    auto* left  = buffer.getWritePointer (0);
    auto* right = isStereo ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float time     = smoothedTime.getNextValue();
        const float feedback = smoothedFeedback.getNextValue();
        const float mix      = smoothedMix.getNextValue();

        // Dry stays at full level up to 50 % mix, the echoes reach full level at 50 %
        const float dryGain = juce::jmin (1.0f, 2.0f * (1.0f - mix));
        const float wetGain = juce::jmin (1.0f, 2.0f * mix);

        const float inL = left[i];
        const float inR = isStereo ? right[i] : inL;

        // Echoes coming out now, darkened by the Tone filter
        lowpass[0] += toneCoeff * (line.popSample (0, time) - lowpass[0]);
        const float echoL = lowpass[0];

        float echoR = echoL;
        if (isStereo)
        {
            lowpass[1] += toneCoeff * (line.popSample (1, time) - lowpass[1]);
            echoR = lowpass[1];
        }

        // What goes into the delay: the input plus the fed-back echoes
        if (pingPong)
        {
            // Input enters on the left only; each side feeds the other, so echoes alternate
            line.pushSample (0, 0.5f * (inL + inR) + feedback * echoR);
            line.pushSample (1, feedback * echoL);
        }
        else
        {
            line.pushSample (0, inL + feedback * echoL);
            if (isStereo)
                line.pushSample (1, inR + feedback * echoR);
        }

        left[i] = dryGain * inL + wetGain * echoL;
        if (isStereo)
            right[i] = dryGain * inR + wetGain * echoR;
    }
}

double Delay::getTailSeconds (float timeMs, float feedback)
{
    // The Tone filter rings on briefly after the last echo (about 2 ms to -60 dB at its darkest setting)
    constexpr double filterRingOut = 0.01;

    const double time = timeMs * 0.001;
    if (feedback <= 0.001f)
        return time + filterRingOut;   // a single echo

    // Each echo is 'feedback' times the last (or quieter, after the Tone filter): count echoes to -60 dB
    const double echoes = std::log (0.001) / std::log ((double) juce::jmin (feedback, 0.95f));
    return time * (echoes + 1.0) + filterRingOut;
}
