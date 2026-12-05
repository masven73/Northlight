# Northlight

Polyphonic JUCE synth (VST3 + standalone) for Windows. Plain Visual Studio solution, no CMake.
README.md has the user-facing guide and the file overview.

## Code structure

- `Source/Parameters.h`: every parameter ID (`ParamID::`) and menu choice list (`Waveform`, `LfoShape`, `LfoTarget`).
  Always use these constants, never string literals or bare menu indices.
- `Source/PluginProcessor`: parameter layout and the audio entry point.
- `Source/DSP/`: sound generation (`SynthVoice`, `Oscillator`, `Lfo`). Effects go here too (e.g. `DSP/Effects/`).
- `Source/GUI/`: the editor and its components (`PresetBar`, `Knob`, `Wheel`, `DarkLookAndFeel`).
- `Source/Presets/`: `PresetManager` (load/save) and `FactoryPresets.cpp` (built-in presets).

Conventions:
- One class per `.h`/`.cpp` pair, named after the class. Header-only only for small or per-sample code.
- Includes are written from `Source/`: `#include "DSP/SynthVoice.h"`.
- A reusable GUI part or DSP block gets its own file instead of growing the editor or voice.
- New source files must be added to both `Northlight.vcxproj` (ItemGroup "Project source")
  and `Northlight.vcxproj.filters` (with the matching DSP/GUI/Presets filter).

## Audio thread (real-time) rules

Everything reached from `processBlock` (voice, oscillators, LFO, effects) runs on the audio thread. There:
- no memory allocation (`new`, growing containers, building `juce::String`s), no locks, no file I/O or logging,
  no waiting on or calling into the GUI;
- allocate and size everything in `prepareToPlay` / `prepare`;
- read parameters through the cached `std::atomic<float>*` pointers; smooth anything that would click.

The GUI changes sound only through parameters (APVTS attachments), never by touching DSP objects.
Async GUI callbacks use `SafePointer`. Follow the existing JUCE code style (space before parentheses,
braces on their own line, `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` in classes).

## Rules that keep presets and DAW projects working

- Never rename a parameter ID or reorder menu choices: presets and projects store IDs and indices.
  New choices go at the end of their list, in the enum and the names list.
- New parameters should default to "off" (e.g. depth/mix 0) so existing presets sound unchanged.
- Parameters added after the first release (1.0.0) get version hint 2 in `ParameterID { id, 2 }`
  (then 3 for the release after, and so on); existing ones keep 1. Hosts use it to keep automation stable.
- Delay, reverb or anything else that rings on after the input stops: `getTailLengthSeconds()` in
  `PluginProcessor.h` must return the longest possible tail, or hosts cut it off.
- Factory presets list only the values they change; the rest load as defaults.
  The DAW sees them as programs, so add new ones at the end of their group.

## Adding a parameter

1. `ParamID` constant in `Parameters.h` (plus an enum + names if it's a menu).
2. Add it to `createParameterLayout()` in `PluginProcessor.cpp`.
3. Read it where it's used (e.g. `SynthVoice` constructor via `getRawParameterValue`).
4. Add its control in `GUI/PluginEditor` and update the README's section for that panel.

## Building

MSBuild from VS 2026 (also the VS Code tasks in `.vscode/tasks.json`):

    "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" Northlight.slnx /m /p:Configuration=Debug /p:Platform=x64 /v:minimal /nologo

Build after every change and keep it free of warnings. The standalone app must be closed before
building, or linking the .exe fails. Output: `bin\<Config>\Standalone\Northlight.exe` and `bin\<Config>\VST3\`.

## Testing with pluginval

After each feature, run pluginval on the Release VST3 and fix anything it reports:

    & "$env:USERPROFILE\Tools\pluginval.exe" --strictness-level 10 --validate-in-process --output-dir "bin\pluginval" "bin\Release\VST3\Northlight.vst3"

Exit code 0 and "SUCCESS" at the end means it passed; the reports land in `bin\pluginval\` (not in git).
Takes about 15 s. The "Skipping vst3 validator" note is expected (Steinberg's separate validator isn't installed).
pluginval (https://github.com/Tracktion/pluginval/releases, Windows zip) is at `%USERPROFILE%\Tools\pluginval.exe`,
outside the repo. If it's missing, ask the user to install it rather than downloading it.

## Working with the user

- Commit and push only when asked. Never commit `.vscode/`.
- Keep README.md in step with features (one section per panel, knob ranges, preset list).
