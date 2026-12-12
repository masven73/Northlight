# Contributing to Northlight

Thanks for helping. Bug reports, presets, fixes and new features are all welcome.

## Reporting a bug

Open an [issue](https://github.com/masven73/Northlight/issues) and include:
- Northlight's version (in the window's header) and whether you use the VST3, AU or standalone app;
- your system (Windows, macOS or Linux, and which version) and your DAW;
- what you did, what you expected, and what happened instead.

The macOS and Linux versions are new and haven't had much testing, so reports from those systems are
especially welcome, even if everything works.

## Before you start

For anything bigger than a small fix (a new control, effect or panel), please open an issue first to talk
about it, so your work fits the plan for the synth.

## Building and testing

The [README](README.md#building) explains how to build on Windows (Visual Studio) and on macOS and Linux (CMake).
Before opening a pull request:
- the build has no compiler warnings;
- the unit tests pass: run `Northlight_Tests` (a Debug build, so JUCE's assertions are on). It ends with
  "ALL TESTS PASSED";
- if you changed DSP code, try it by ear in the standalone app or a DAW.

Each pull request is built and tested automatically on Windows, macOS and Linux, and can only be merged once
all three pass. For a first pull request, a maintainer starts that build by hand.

## Rules that keep existing projects and presets working

Users' DAW projects and presets store parameter IDs and menu positions. Breaking them changes the sound of
songs people have already made, so:
- **Never rename a parameter ID** (`ParamID::` in `Source/Parameters.h`) and never reorder menu choices.
  New menu choices go at the end of their list, in both the enum and the names list.
- **New parameters default to "off"** (a depth or mix of 0, for example), so existing presets sound unchanged.
- **Version hint:** a new parameter gets the hint of the next release in `juce::ParameterID { id, hint }`
  (see the comments in `PluginProcessor.cpp`); existing parameters keep theirs.
- **New factory presets go at the end of the list** in `Source/Presets/FactoryPresets.cpp`: DAWs number
  presets by their position. Give a preset only the values it changes, put it in the right category, and keep
  its level below 0 dBFS when a 4-note chord is played at full velocity (the tests check this).
- **Effects that ring on** (delay, reverb and the like) must be counted in `getTailLengthSeconds()`,
  or DAWs cut the tail off.

## Code

- Code that runs on the audio thread (everything reached from `processBlock`: voices, oscillators, LFO,
  effects) must not allocate memory, lock, log, touch files or call into the GUI. Prepare everything in
  `prepareToPlay`, read parameters through the cached atomic pointers, and smooth changes that would click.
- The GUI changes the sound only through parameters, never by calling DSP code directly.
- Follow the existing JUCE style: a space before parentheses, braces on their own line,
  `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` in classes.
- One class per `.h`/`.cpp` pair, named after the class; includes are written from `Source/`
  (`#include "DSP/SynthVoice.h"`).
- The code must build on all three systems: no Windows-only APIs.
- New source files: add them to `Northlight.vcxproj` and `Northlight.vcxproj.filters` (Visual Studio does this
  for you with Add > Existing Item). CMake finds them by itself.
- New DSP blocks get their own tests in `Tests/` (and in `Northlight_Tests.vcxproj`).
- Update the README when you add or change a control: each panel has its own section.
- Don't change files in `JUCE/`: it is an unchanged copy of the JUCE release.

## License

Northlight is licensed under the [GNU AGPLv3](LICENSE). By contributing, you agree that your contribution is
licensed under the same terms.
