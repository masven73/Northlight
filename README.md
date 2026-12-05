# Simple Synth (JUCE)

Polyphonic synth (8 voices) with two oscillators: Sine/Saw/Square/Triangle/Pulse (anti-aliased, Pulse with adjustable width)
and Noise; Osc 2 has octave, semitone and detune settings and a mix control. Amp ADSR, low-pass filter (cutoff/resonance)
with its own ADSR envelope (Env Amount in octaves, negative sweeps down), an LFO (Sine/Triangle/Saw/Square/Random
to cutoff, pitch, volume or pulse width), gain.
Custom dark UI with an on-screen keyboard, pitch wheel and mod wheel (vibrato). The standalone app supports ASIO.

The on-screen wheels send the same MIDI messages as a hardware controller's wheels, and follow them when
you move the wheels on your MIDI keyboard. The Bend knob sets the pitch wheel's range (semitones),
Vib Rate the vibrato speed. Double-click the mod wheel to reset it.

## Presets
The menu in the header has factory presets (Init, Plucky Bass, Acid Bass, Sub Bass, Soft Pad,
Bright Lead, Downsweep, Flute, Chip Lead, Shaker, Wind Sweep, and with two oscillators: Supersaw Lead,
Fat Bass, Fifths Pad, Breathy Flute, Organ, Pulse Pad, and with the LFO: Wobble Bass, Tremolo Organ,
PWM Strings, Random Bleeps) and your own. `<` / `>` step through them, Save stores the current settings
as a user preset, Delete removes the selected user preset.

User presets are XML files in `%APPDATA%\Simple Synth\Presets` (shared by the app and the VST3).
Factory presets are defined in `Source/PresetManager.cpp`; in a DAW they also appear as programs.

Minimal Visual Studio 2026 solution without CMake. JUCE 9.0.6 (only the modules needed) is in `JUCE/modules`.

## Files
- `SimpleSynth.slnx`: the solution
- `SimpleSynth.vcxproj`: static library with the synth code and JUCE (compiled once)
- `SimpleSynth_Standalone.vcxproj`: standalone app (.exe), links SimpleSynth
- `SimpleSynth_VST3.vcxproj`: VST3 plugin, links SimpleSynth
- `SimpleSynth.props`: settings shared by all three (plugin name, codes, JUCE flags)
- `Source/`: the synth code

## Building
1. Visual Studio 2026 with "Desktop development with C++".
2. Open `SimpleSynth.slnx`, choose Debug/Release x64 and build.
   Set `SimpleSynth_Standalone` as the startup project to test directly.

From the command line (Developer PowerShell for VS 2026):

    msbuild SimpleSynth.slnx /m /p:Configuration=Release /p:Platform=x64

## Output
- `bin/<Config>/Standalone/Simple Synth.exe`
- `bin/<Config>/VST3/Simple Synth.vst3/`: copy the whole folder to `C:\Program Files\Common Files\VST3\`

## ASIO (standalone)
Options > Audio/MIDI Settings > Audio device type: ASIO, then pick your driver (e.g. Yamaha Steinberg USB ASIO).

Add new source files to `SimpleSynth.vcxproj` (ItemGroup "Project source"), or via Add > Existing Item on that project in Visual Studio.
