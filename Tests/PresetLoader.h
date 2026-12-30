#pragma once

#include "PluginProcessor.h"

// Loads a preset into the processor for the command line tools. preset is one of:
//   - "init" or a factory preset's name;
//   - a file: a preset saved in Northlight (.xml), or a .vstpreset saved by a host;
//   - the name of a preset saved in Northlight, without folder or .xml (from Documents/Northlight/Presets).
namespace PresetLoader
{
    struct Result
    {
        bool loaded = false;
        juce::String name;      // the preset's name
        juce::String source;    // where it came from, in words; or what went wrong
    };

    Result load (NorthlightProcessor& processor, const juce::String& preset);
}
