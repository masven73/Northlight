#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include <vector>

//==============================================================================
// The presets built into the synth. Each lists only the parameters it changes;
// everything else is set to its default when the preset loads.
struct FactoryPreset
{
    const char* name;
    std::map<juce::String, float> values;   // parameter ID -> real value (seconds, Hz, 0..1, menu index, ...)
};

// In menu order. The DAW sees these as programs, so new ones go at the end of their group.
const std::vector<FactoryPreset>& getFactoryPresets();
