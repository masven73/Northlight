#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

//==============================================================================
// An ADSR envelope with the curves of an analog synth's: each stage is a capacitor charging or discharging
// (an exponential curve) towards a target a little beyond where the stage ends, so it still gets there in
// the set time and then stops, without a long tail.
//
// - Attack rises fast at first and rounds off as it reaches the top.
// - Decay and Release fall fast right after they begin and slow down towards the end; then the very end drops away
//   to silence. That early fall is what makes a filter envelope "snap" (a pluck's bite) where a linear one sounds soft.
//
// Times mean the same as in juce::ADSR: Attack is the time from 0 to the top, Decay from the top to the Sustain
// level, Release from wherever the key was let go to 0. Measured against a Korg Polysix: at 20 % of the Decay
// time the level is about 6 dB down, at 60 % about 20 dB.
class AnalogEnvelope
{
public:
    AnalogEnvelope() = default;

    void setSampleRate (double newRate)
    {
        jassert (newRate > 0.0);
        sampleRate = newRate;
        updateCoefficients();
    }

    void setParameters (const juce::ADSR::Parameters& newParameters)
    {
        parameters = newParameters;
        updateCoefficients();
    }

    const juce::ADSR::Parameters& getParameters() const noexcept { return parameters; }

    // Starts (or restarts) the attack from the current level, so a retriggered note doesn't click
    void noteOn() noexcept { stage = Stage::attack; }

    void noteOff() noexcept
    {
        if (stage == Stage::idle)
            return;

        if (level < silence)
        {
            reset();
            return;
        }

        stage = Stage::release;
        releaseTarget = -undershoot * level;   // 0 is reached in the Release time, whatever the level
    }

    void reset() noexcept
    {
        stage = Stage::idle;
        level = 0.0f;
    }

    bool isActive() const noexcept { return stage != Stage::idle; }

    float getNextSample() noexcept
    {
        switch (stage)
        {
            case Stage::idle:
                return 0.0f;

            case Stage::attack:
                level = attackTarget + (level - attackTarget) * attackCoeff;
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = Stage::decay;
                }
                break;

            case Stage::decay:
            {
                const float sustainLevel = parameters.sustain;
                const float target = sustainLevel - undershoot * (1.0f - sustainLevel);
                level = target + (level - target) * decayCoeff;
                if (level - sustainLevel < silence)
                {
                    level = sustainLevel;
                    stage = Stage::sustain;
                }
                break;
            }

            case Stage::sustain:
                level = parameters.sustain + (level - parameters.sustain) * sustainCoeff;   // follows the knob smoothly
                break;

            case Stage::release:
                level = releaseTarget + (level - releaseTarget) * releaseCoeff;
                if (level <= 0.0f)
                    reset();
                break;
        }

        return level;
    }

    // Where each stage aims past its end, as a fraction of the stage's range. Smaller = a longer, quieter end of
    // the curve. Attack: like an analog envelope's capacitor charging towards a voltage above its peak.
    static constexpr float overshoot  = 0.3f;
    // Decay and Release: fitted to the Polysix (-6 dB at about 20 % of the time, -20 dB at about 60 %, 0 at 100 %)
    static constexpr float undershoot = 0.025f;

private:
    enum class Stage { idle, attack, decay, sustain, release };

    // Per-sample factor for a curve that covers 'ratio' (start-to-target / end-to-target) in 'seconds'
    float coefficient (float seconds, float ratio) const
    {
        const double samples = juce::jmax (1.0, (double) seconds * sampleRate);
        return (float) std::exp (-std::log ((double) ratio) / samples);
    }

    void updateCoefficients()
    {
        attackCoeff  = coefficient (parameters.attack,  (1.0f + overshoot) / overshoot);
        decayCoeff   = coefficient (parameters.decay,   (1.0f + undershoot) / undershoot);
        releaseCoeff = coefficient (parameters.release, (1.0f + undershoot) / undershoot);
        sustainCoeff = coefficient (0.02f, 100.0f);    // a Sustain change takes about 20 ms, like the other knobs
    }

    static constexpr float attackTarget = 1.0f + overshoot;
    static constexpr float silence      = 1.0e-5f;   // -100 dB: counts as done

    juce::ADSR::Parameters parameters;
    double sampleRate = 44100.0;

    Stage stage = Stage::idle;
    float level = 0.0f;
    float releaseTarget = 0.0f;
    float attackCoeff = 0.0f, decayCoeff = 0.0f, releaseCoeff = 0.0f, sustainCoeff = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AnalogEnvelope)
};
