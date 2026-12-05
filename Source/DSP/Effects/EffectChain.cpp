#include "DSP/Effects/EffectChain.h"
#include "Parameters.h"

EffectChain::EffectChain (juce::AudioProcessorValueTreeState& state)
{
    chorusRate    = getRawParameter (state, ParamID::chorusRate);
    chorusDepth   = getRawParameter (state, ParamID::chorusDepth);
    chorusMix     = getRawParameter (state, ParamID::chorusMix);
    delayMode     = getRawParameter (state, ParamID::delayMode);
    delayTime     = getRawParameter (state, ParamID::delayTime);
    delayFeedback = getRawParameter (state, ParamID::delayFeedback);
    delayTone     = getRawParameter (state, ParamID::delayTone);
    delayMix      = getRawParameter (state, ParamID::delayMix);
    reverbSize    = getRawParameter (state, ParamID::reverbSize);
    reverbDamping = getRawParameter (state, ParamID::reverbDamping);
    reverbMix     = getRawParameter (state, ParamID::reverbMix);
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
