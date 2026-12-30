#pragma once

#include "PluginProcessor.h"

// Northlight_Tests.exe --preset-to-cpp <preset> [category]
// Prints a preset as an entry for FactoryPresets.cpp (see PresetTool.cpp). Returns the exit code.
namespace PresetTool
{
    int run (const juce::StringArray& args);

    // The entry for the processor's current sound: only the values that differ from the defaults, one line per section.
    // category: a PresetCategory name as in the code ("pad"); without one, the entry has a comment to replace.
    juce::String createEntry (NorthlightProcessor& processor, const juce::String& name, const juce::String& category);

    // One parameter's value as written in the entry ("0.35f", "Waveform::saw"), or empty when it's the default.
    // value is set to the number that text stands for.
    juce::String getValueText (juce::RangedAudioParameter& parameter, float& value);

    // The IDs of all parameters an entry can have, in the order it lists them
    juce::StringArray getParameterOrder();
}
