#include "DSP/Effects/EffectChain.h"
#include "Parameters.h"

EffectChain::EffectChain (juce::AudioProcessorValueTreeState& state)
{
    chorusRate    = getRawParameter (state, ParamID::chorusRate);
    chorusDepth   = getRawParameter (state, ParamID::chorusDepth);
    chorusMix     = getRawParameter (state, ParamID::chorusMix);
    chorusMode    = getRawParameter (state, ParamID::chorusMode);
    delayMode     = getRawParameter (state, ParamID::delayMode);
    delayTime     = getRawParameter (state, ParamID::delayTime);
    delayFeedback = getRawParameter (state, ParamID::delayFeedback);
    delayTone     = getRawParameter (state, ParamID::delayTone);
    delayMix      = getRawParameter (state, ParamID::delayMix);
    delaySync     = getRawParameter (state, ParamID::delaySync);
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
    startOfPlayback = true;
}

void EffectChain::updateParameters()
{
    chorus.setParameters (chorusRate->load(), chorusDepth->load(), chorusMix->load());
    chorus.setMode ((int) chorusMode->load());
    delay.setParameters ((int) delayMode->load(), getDelayTimeMs(), delayFeedback->load(), delayTone->load(), delayMix->load());
    reverb.setParameters (reverbSize->load(), reverbDamping->load(), reverbMix->load());
}

// The Time knob, or the synced note length (up to the delay's longest time: 1 bar at 120 BPM)
float EffectChain::getDelayTimeMs() const
{
    const int division = (int) delaySync->load();
    if (division == SyncDivision::off)
        return delayTime->load();

    return (float) juce::jmin (SyncDivision::getMs (division, tempo.load()), Delay::maxTimeSeconds * 1000.0);
}

void EffectChain::process (juce::AudioBuffer<float>& buffer)
{
    updateParameters();

    // The host's tempo only arrives with the first block: start a synced delay at that time instead of gliding to it
    if (std::exchange (startOfPlayback, false))
        delay.reset();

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
        tail += Delay::getTailSeconds (getDelayTimeMs(), delayFeedback->load());

    if (reverbMix->load() > 0.0f)
        tail += Reverb::getTailSeconds (reverbSize->load());

    return tail;
}
