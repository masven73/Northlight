#pragma once

#include "DSP/AnalogEnvelope.h"
#include "Parameters.h"

//==============================================================================
// A voice's ADSR envelope, with a choice of curve (EnvCurve): Linear is juce::ADSR, as in Northlight 1.0-1.2;
// Analog is AnalogEnvelope. A new curve applies from the next note that starts from silence, so a sounding
// note never jumps.
class Envelope
{
public:
    Envelope() = default;

    void setSampleRate (double sampleRate)
    {
        linear.setSampleRate (sampleRate);
        analog.setSampleRate (sampleRate);
    }

    void setCurve (int newCurve) noexcept
    {
        nextCurve = newCurve;
        if (! isActive())
            curve = nextCurve;
    }

    // juce::ADSR::setParameters recalculates the release speed from the sustain level, replacing
    // the one noteOff() worked out from the level the key was released at. Calling it every block
    // made releases too slow after a note let go during attack/decay, and with Sustain at 0 they
    // never ended. So: only apply changed settings, and restart a running release from the current level.
    void setParameters (const juce::ADSR::Parameters& p)
    {
        const auto& current = linear.getParameters();
        if (juce::exactlyEqual (p.attack, current.attack) && juce::exactlyEqual (p.decay, current.decay)
            && juce::exactlyEqual (p.sustain, current.sustain) && juce::exactlyEqual (p.release, current.release))
            return;

        linear.setParameters (p);
        analog.setParameters (p);

        if (released)
            linear.noteOff();
    }

    // When continuing (legato), both curves attack from their current level, so there's no click
    void noteOn() noexcept
    {
        if (! isActive())
            reset();   // from silence: both curves start from 0, with the curve chosen now

        released = false;
        linear.noteOn();
        analog.noteOn();
    }

    void noteOff() noexcept
    {
        released = true;
        linear.noteOff();
        analog.noteOff();
    }

    void reset() noexcept
    {
        released = false;
        linear.reset();
        analog.reset();
        curve = nextCurve;
    }

    bool isActive() const noexcept { return curve == EnvCurve::analog ? analog.isActive() : linear.isActive(); }

    float getNextSample() noexcept
    {
        return curve == EnvCurve::analog ? analog.getNextSample() : linear.getNextSample();
    }

private:
    // Both get every note event, but only the chosen one is run (and so moves on)
    juce::ADSR linear;
    AnalogEnvelope analog;
    int  curve     = EnvCurve::linear;
    int  nextCurve = EnvCurve::linear;
    bool released  = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Envelope)
};
