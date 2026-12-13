#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Effects/Chorus.h"
#include "DSP/Effects/Delay.h"
#include "DSP/Effects/Reverb.h"
#include "Parameters.h"

//==============================================================================
// The effects after the synth, in order: chorus -> delay -> reverb.
// The delay time is the Time knob, or with Delay Sync on a note length at the host's tempo.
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

    // The host's tempo in BPM, for the synced delay (set by the processor every block)
    void setTempo (double bpm) noexcept { tempo = bpm; }

    // How long the effects keep sounding after the synth goes quiet, with the current settings.
    // Effects at Mix 0 add nothing.
    double getTailLengthSeconds() const;

private:
    void updateParameters();
    float getDelayTimeMs() const;

    Chorus chorus;
    Delay  delay;
    Reverb reverb;

    std::atomic<float>* chorusRate    = nullptr;
    std::atomic<float>* chorusDepth   = nullptr;
    std::atomic<float>* chorusMix     = nullptr;
    std::atomic<float>* chorusMode    = nullptr;
    std::atomic<float>* delayMode     = nullptr;
    std::atomic<float>* delayTime     = nullptr;
    std::atomic<float>* delayFeedback = nullptr;
    std::atomic<float>* delayTone     = nullptr;
    std::atomic<float>* delayMix      = nullptr;
    std::atomic<float>* delaySync     = nullptr;
    std::atomic<float>* reverbSize    = nullptr;
    std::atomic<float>* reverbDamping = nullptr;
    std::atomic<float>* reverbMix     = nullptr;

    std::atomic<double> tempo { SyncDivision::defaultTempo };   // also read by getTailLengthSeconds() on another thread
    bool startOfPlayback = true;   // the first block after prepare(): the delay jumps to its settings

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectChain)
};
