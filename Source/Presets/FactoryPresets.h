#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include <vector>

//==============================================================================
// Where a factory preset appears in the preset menu (one submenu per category, in this order).
// Only for the menu: the DAW's program numbers follow the order of getFactoryPresets().
namespace PresetCategory
{
    enum Type { init, bass, lead, brass, pad, keys, pluck, arp, drums, fx, lukas, count };
    inline const juce::StringArray names { "Init", "Bass", "Lead", "Brass", "Pad", "Keys", "Pluck", "Arp", "Drums", "FX",
                                           "Lukas Lundh Presets" };
}

//==============================================================================
// The presets built into the synth. Each lists only the parameters it changes;
// everything else is set to its default when the preset loads.
struct FactoryPreset
{
    const char* name;
    PresetCategory::Type category;
    std::map<juce::String, float> values;   // parameter ID -> real value (seconds, Hz, 0..1, menu index, ...)
};

// The DAW sees these as programs, in this order: new ones always go at the end (their category
// puts them in the right submenu). Only Init has the Init category; it stays first.
const std::vector<FactoryPreset>& getFactoryPresets();
