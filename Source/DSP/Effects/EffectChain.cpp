#include "DSP/Effects/EffectChain.h"
#include "Parameters.h"

EffectChain::EffectChain (juce::AudioProcessorValueTreeState& state)
{
    auto get = [&state] (const char* id)
    {
        auto* p = state.getRawParameterValue (id);
        jassert (p != nullptr);   // every ID in Parameters.h must be in the parameter layout
        return p;
    };

    chorusRate    = get (ParamID::chorusRate);
    chorusDepth   = get (ParamID::chorusDepth);
    chorusMix     = get (ParamID::chorusMix);
    delayMode     = get (ParamID::delayMode);
    delayTime     = get (ParamID::delayTime);
    delayFeedback = get (ParamID::delayFeedback);
    delayTone     = get (ParamID::delayTone);
    delayMix      = get (ParamID::delayMix);
    reverbSize    = get (ParamID::reverbSize);
    reverbDamping = get (ParamID::reverbDamping);
    reverbMix     = get (ParamID::reverbMix);
}

void EffectChain::prepare (double sampleRate, int maxBlockSize)
{
    // Parameters first, so each effect starts at the current settings instead of smoothing towards them
    chorus.prepare (sampleRate, maxBlockSize);
    delay.prepare (sampleRate, maxBlockSize);
    updateParameters();
    reverb.prepare (sampleRate);
    chorus.reset();
    delay.reset();
}

void EffectChain::updateParameters()
{
    chorus.setParameters (chorusRate->load(), chorusDepth->load(), chorusMix->load());
    delay.setParameters ((int) delayMode->load(), delayTime->load(), delayFeedback->load(), delayTone->load(), delayMix->load());
    reverb.setParameters (reverbSize->load(), reverbDamping->load(), reverbMix->load());
}

void EffectChain::process (juce::AudioBuffer<float>& buffer)
{
    updateParameters();

    chorus.process (buffer);
    delay.process (buffer);
    reverb.process (buffer);
}

double EffectChain::getTailLengthSeconds() const
{
    // In series, so the tails add up
    double tail = 0.0;

    if (chorusMix->load() > 0.0f)
        tail += Chorus::maxDelaySeconds;

    if (delayMix->load() > 0.0f)
        tail += Delay::getTailSeconds (delayTime->load(), delayFeedback->load());

    if (reverbMix->load() > 0.0f)
        tail += Reverb::getTailSeconds (reverbSize->load());

    return tail;
}
