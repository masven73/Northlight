#include "DSP/Effects/Chorus.h"
#include "Parameters.h"

void Chorus::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;

    delay.prepare ({ sampleRate, (juce::uint32) maxBlockSize, 2 });
    delay.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate) + 4);   // + room for interpolation

    smoothedDepth.reset (sampleRate, 0.05);
    smoothedMix.reset (sampleRate, 0.05);

    fixedDelay.prepare ({ sampleRate, (juce::uint32) maxBlockSize, 2 });   // one per side, both fed the mono input
    fixedDelay.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate) + 4);
    smoothedCentreMs.reset (sampleRate, 0.05);
    smoothedSwingMs.reset (sampleRate, 0.05);
    smoothedRightSweep.reset (sampleRate, 0.05);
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
    lowPass1 = lowPass2 = {};
    smoothedCentreMs.setCurrentAndTargetValue (smoothedCentreMs.getTargetValue());
    smoothedRightSweep.setCurrentAndTargetValue (smoothedRightSweep.getTargetValue());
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
        smoothedRightSweep.setTargetValue (newMode == ChorusMode::oneAndTwo ? 1.0 : -1.0);

        if (mode == ChorusMode::classic)   // coming from Classic: start at this mode's range, no glide
        {
            smoothedCentreMs.setCurrentAndTargetValue (smoothedCentreMs.getTargetValue());
            smoothedSwingMs.setCurrentAndTargetValue (smoothedSwingMs.getTargetValue());
            smoothedRightSweep.setCurrentAndTargetValue (smoothedRightSweep.getTargetValue());
        }
    }

    smoothedFixedAmount.setTargetValue (isFixed ? 1.0f : 0.0f);
    mode = newMode;
}

std::array<float, 2> Chorus::processFixed (float input)
{
    const double centre     = smoothedCentreMs.getNextValue();
    const double swing      = smoothedSwingMs.getNextValue();
    const double rightSweep = smoothedRightSweep.getNextValue();

    // Triangle LFO, -1..1
    const double triangle = 4.0 * std::abs (fixedPhase - 0.5) - 1.0;
    fixedPhase += fixedRate / sampleRate;
    if (fixedPhase >= 1.0)
        fixedPhase -= 1.0;

    const double msToSamples = sampleRate / 1000.0;
    const double delayMs[2]  = { centre + triangle * swing, centre + rightSweep * triangle * swing };
    std::array<float, 2> wet {};

    for (size_t side = 0; side < 2; ++side)
    {
        fixedDelay.pushSample ((int) side, input);
        const float delayed = fixedDelay.popSample ((int) side, (float) (delayMs[side] * msToSamples));

        // Bucket-brigade colour: duller. No saturation: the chorus runs before Gain, where a held chord can peak well
        // above full scale, so any fixed clipping point would distort chords (heard as crackle).
        lowPass1[side] = delayed + lowPassCoeff * (lowPass1[side] - delayed);
        lowPass2[side] = lowPass1[side] + lowPassCoeff * (lowPass2[side] - lowPass1[side]);
        wet[side] = lowPass2[side];
    }

    return wet;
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
        const auto fixedWet = processFixed (monoIn);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            if (juce::exactlyEqual (fixedAmount, 0.0f))
            {
                buffer.setSample (ch, i, classic[ch]);   // Classic: exactly as before
                continue;
            }

            // Each side: its dry sound and its own delayed copy (a mono buffer gets the left one)
            const float fixed = dry[ch] + mix * (fixedWet[(size_t) ch] - dry[ch]);
            buffer.setSample (ch, i, juce::exactlyEqual (fixedAmount, 1.0f) ? fixed
                                                                            : classic[ch] + fixedAmount * (fixed - classic[ch]));
        }
    }
}
