#pragma once

#include <juce_core/juce_core.h>

// Northlight_Tests.exe --render <preset|init> <midi file> <out.wav> [paramID=value ...]
// Plays a MIDI file through Northlight into a WAV file (see RenderTool.cpp). Returns the exit code.
namespace RenderTool
{
    int run (const juce::StringArray& args);
}
