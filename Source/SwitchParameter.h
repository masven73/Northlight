#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// An on/off parameter that only ever reports 0 or 1 to the host.
//
// juce::AudioParameterBool reports the number the host last sent, e.g. 0.2 for "off". Loading a project where the
// switch is off then changes nothing (0.2 already counts as off), and the host reads back 0.2 instead of 0.
class SwitchParameter : public juce::AudioParameterBool
{
public:
    using juce::AudioParameterBool::AudioParameterBool;

private:
    float getValue() const override { return get() ? 1.0f : 0.0f; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwitchParameter)
};
