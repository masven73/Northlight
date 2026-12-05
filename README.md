# Simple Synth (JUCE)

Polyphonic synth (8 voices): Sine/Saw/Square (PolyBLEP), ADSR, low-pass filter (cutoff/resonance), gain.
Custom dark UI with an on-screen keyboard, pitch wheel and mod wheel (vibrato). The standalone app supports ASIO.

The on-screen wheels send the same MIDI messages as a hardware controller's wheels, and follow them when
you move the wheels on your MIDI keyboard. The Bend knob sets the pitch wheel's range (semitones),
Vib Rate the vibrato speed. Double-click the mod wheel to reset it.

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
