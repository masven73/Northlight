#include "DSP/Effects/Chorus.h"

void Chorus::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;

    delay.prepare ({ sampleRate, (juce::uint32) maxBlockSize, 2 });
    delay.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate) + 4);   // + room for interpolation

    smoothedDepth.reset (sampleRate, 0.05);
    smoothedMix.reset (sampleRate, 0.05);

    reset();
}

void Chorus::reset()
{
    delay.reset();
    phase = 0.0;
    smoothedDepth.setCurrentAndTargetValue (smoothedDepth.getTargetValue());
    smoothedMix.setCurrentAndTargetValue (smoothedMix.getTargetValue());
}

void Chorus::setParameters (float rateHz, float depth, float mix)
{
    rate = rateHz;
    smoothedDepth.setTargetValue (depth);
    smoothedMix.setTargetValue (mix);
}

void Chorus::process (juce::AudioBuffer<float>& buffer)
{
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples  = buffer.getNumSamples();
    const double msToSamples = sampleRate / 1000.0;
    const double increment   = rate / sampleRate;   // LFO phase per sample

    for (int i = 0; i < numSamples; ++i)
    {
        const double depth = smoothedDepth.getNextValue();
        const float  mix   = smoothedMix.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            // Right channel half a cycle behind the left: one side's delay grows while the other's shrinks
            const double lfo     = std::sin (juce::MathConstants<double>::twoPi * (phase + 0.5 * ch));
            const double delayMs = centreDelayMs + lfo * depth * maxSwingMs;

            auto* data = buffer.getWritePointer (ch);
            const float dry = data[i];

            delay.pushSample (ch, dry);
            const float wet = delay.popSample (ch, (float) (delayMs * msToSamples));

            data[i] = dry + mix * (wet - dry);
        }

        phase += increment;
        if (phase >= 1.0)
            phase -= 1.0;
    }
}
