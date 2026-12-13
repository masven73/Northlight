#include "DSP/Effects/Chorus.h"
#include "Parameters.h"

void Chorus::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;

    delay.prepare ({ sampleRate, (juce::uint32) maxBlockSize, 2 });
    delay.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate) + 4);   // + room for interpolation

    smoothedDepth.reset (sampleRate, 0.05);
    smoothedMix.reset (sampleRate, 0.05);

    fixedDelay.prepare ({ sampleRate, (juce::uint32) maxBlockSize, 1 });
    fixedDelay.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate) + 4);
    smoothedCentreMs.reset (sampleRate, 0.05);
    smoothedSwingMs.reset (sampleRate, 0.05);
    smoothedFixedAmount.reset (sampleRate, 0.03);

    // Two one-pole low-passes at 8 kHz on the delayed path, like the filters around a bucket-brigade chip
    lowPassCoeff = (float) std::exp (-juce::MathConstants<double>::twoPi * 8000.0 / sampleRate);

    reset();
}

void Chorus::reset()
{
    delay.reset();
    phase = 0.0;
    smoothedDepth.setCurrentAndTargetValue (smoothedDepth.getTargetValue());
    smoothedMix.setCurrentAndTargetValue (smoothedMix.getTargetValue());

    fixedDelay.reset();
    fixedPhase = 0.0;
    lowPass1 = lowPass2 = 0.0f;
    smoothedCentreMs.setCurrentAndTargetValue (smoothedCentreMs.getTargetValue());
    smoothedSwingMs.setCurrentAndTargetValue (smoothedSwingMs.getTargetValue());
    smoothedFixedAmount.setCurrentAndTargetValue (smoothedFixedAmount.getTargetValue());
}

Chorus::FixedMode Chorus::fixedMode (int m)
{
    // LFO rates and delay ranges of the Juno-60's chorus
    switch (m)
    {
        case ChorusMode::two:       return { 0.863, 1.66, 5.35 };
        case ChorusMode::oneAndTwo: return { 9.75,  3.30, 3.70 };
        default:                    return { 0.513, 1.66, 5.35 };   // I
    }
}

void Chorus::setMode (int newMode)
{
    newMode = juce::jlimit (0, (int) ChorusMode::count - 1, newMode);
    const bool isFixed = newMode != ChorusMode::classic;

    if (isFixed)
    {
        const auto settings = fixedMode (newMode);
        fixedRate = settings.rateHz;
        smoothedCentreMs.setTargetValue (0.5 * (settings.minDelayMs + settings.maxDelayMs));
        smoothedSwingMs.setTargetValue (0.5 * (settings.maxDelayMs - settings.minDelayMs));

        if (mode == ChorusMode::classic)   // coming from Classic: start at this mode's range, no glide
        {
            smoothedCentreMs.setCurrentAndTargetValue (smoothedCentreMs.getTargetValue());
            smoothedSwingMs.setCurrentAndTargetValue (smoothedSwingMs.getTargetValue());
        }
    }

    smoothedFixedAmount.setTargetValue (isFixed ? 1.0f : 0.0f);
    mode = newMode;
}

float Chorus::processFixed (float input)
{
    const double centre = smoothedCentreMs.getNextValue();
    const double swing  = smoothedSwingMs.getNextValue();

    // Triangle LFO, -1..1
    const double triangle = 4.0 * std::abs (fixedPhase - 0.5) - 1.0;
    fixedPhase += fixedRate / sampleRate;
    if (fixedPhase >= 1.0)
        fixedPhase -= 1.0;

    fixedDelay.pushSample (0, input);
    float wet = fixedDelay.popSample (0, (float) ((centre + triangle * swing) * sampleRate / 1000.0));

    // Bucket-brigade colour: duller. No saturation: the chorus runs before Gain, where a held chord can peak well
    // above full scale, so any fixed clipping point would distort chords (heard as crackle).
    lowPass1 = wet + lowPassCoeff * (lowPass1 - wet);
    lowPass2 = lowPass1 + lowPassCoeff * (lowPass2 - lowPass1);
    return lowPass2;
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
        const float  fixedAmount = smoothedFixedAmount.getNextValue();   // 0 = Classic only, 1 = fixed mode only

        float dry[2] = { 0.0f, 0.0f }, classic[2] = { 0.0f, 0.0f };

        for (int ch = 0; ch < numChannels; ++ch)
        {
            // Right channel half a cycle behind the left: one side's delay grows while the other's shrinks
            const double lfo     = std::sin (juce::MathConstants<double>::twoPi * (phase + 0.5 * ch));
            const double delayMs = centreDelayMs + lfo * depth * maxSwingMs;

            dry[ch] = buffer.getSample (ch, i);

            delay.pushSample (ch, dry[ch]);
            const float wet = delay.popSample (ch, (float) (delayMs * msToSamples));

            classic[ch] = dry[ch] + mix * (wet - dry[ch]);
        }

        phase += increment;
        if (phase >= 1.0)
            phase -= 1.0;

        // The fixed modes' delay always runs, so a mode switch crossfades into a filled delay
        const float monoIn = numChannels > 1 ? 0.5f * (dry[0] + dry[1]) : dry[0];
        const float fixedWet = processFixed (monoIn);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            if (juce::exactlyEqual (fixedAmount, 0.0f))
            {
                buffer.setSample (ch, i, classic[ch]);   // Classic: exactly as before
                continue;
            }

            // Delayed copy added on the left, subtracted on the right
            const float wet   = ch == 0 ? fixedWet : -fixedWet;
            const float fixed = dry[ch] + mix * (wet - dry[ch]);
            buffer.setSample (ch, i, juce::exactlyEqual (fixedAmount, 1.0f) ? fixed
                                                                            : classic[ch] + fixedAmount * (fixed - classic[ch]));
        }
    }
}
