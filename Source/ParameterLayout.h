#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// Every parameter of the synth: ID, version hint, name, range, default value and how its value is shown as text.
// The IDs and menu choices are in Parameters.h.
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
