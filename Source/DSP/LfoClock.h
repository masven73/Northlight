#pragma once

#include "Parameters.h"

//==============================================================================
// One LFO's speed, and the clock it follows when its Free switch is on. NorthlightSynthesiser owns one per LFO and all
// voices read it, so free-running LFOs move together in every note, like the single LFO of a classic analog synth.
//
// Normally the clock just runs on. With Sync on and the host playing it follows the song position instead, so the
// LFO is on the beat, and the same every time the song is played.
class LfoClock
{
public:
    LfoClock (juce::AudioProcessorValueTreeState& state, const char* rateID, const char* syncID)
        : rate (getRawParameter (state, rateID)), sync (getRawParameter (state, syncID))
    {
    }

    // At the start of every block. songPosition: in quarter notes, empty unless the host is playing.
    void startBlock (double sampleRate, double bpm, juce::Optional<double> songPosition) noexcept
    {
        const int  division = (int) sync->load();
        const bool synced   = division != SyncDivision::off;
        increment = (synced ? SyncDivision::getHz (division, bpm) : (double) rate->load()) / sampleRate;

        if (synced && songPosition.hasValue())
            position = *songPosition / SyncDivision::getBeats (division);
    }

    void advance (int numSamples) noexcept    { position += increment * numSamples; }

    double getIncrement() const noexcept      { return increment; }   // cycles per sample, also for LFOs that restart
    double getPosition() const noexcept       { return position; }    // in cycles: 2.25 = a quarter into the third one

private:
    std::atomic<float>* const rate;
    std::atomic<float>* const sync;
    double increment = 0.0;
    double position  = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LfoClock)
};
