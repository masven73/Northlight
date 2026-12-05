#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Effects/Chorus.h"
#include "DSP/Effects/Delay.h"
#include "DSP/Effects/Reverb.h"

//==============================================================================
// The effects after the synth, in order: chorus -> delay -> reverb.
// Reads its own parameters, so the processor only calls prepare() and process().
//
// Every effect always runs, even at Mix 0, so its buffers hold current audio
// when it's turned up (no burst of old sound).
class EffectChain
{
public:
    explicit EffectChain (juce::AudioProcessorValueTreeState&);

    void prepare (double sampleRate, int maxBlockSize);
    void process (juce::AudioBuffer<float>& buffer);

    // How long the effects keep sounding after the synth goes quiet, with the current settings.
    // Effects at Mix 0 add nothing.
    double getTailLengthSeconds() const;

private:
    void updateParameters();

    Chorus chorus;
    Delay  delay;
    Reverb reverb;

    std::atomic<float>* chorusRate    = nullptr;
    std::atomic<float>* chorusDepth   = nullptr;
    std::atomic<float>* chorusMix     = nullptr;
    std::atomic<float>* delayMode     = nullptr;
    std::atomic<float>* delayTime     = nullptr;
    std::atomic<float>* delayFeedback = nullptr;
    std::atomic<float>* delayTone     = nullptr;
    std::atomic<float>* delayMix      = nullptr;
    std::atomic<float>* reverbSize    = nullptr;
    std::atomic<float>* reverbDamping = nullptr;
    std::atomic<float>* reverbMix     = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectChain)
};
