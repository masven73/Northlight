# Northlight

Polyphonic JUCE synth (VST3 + standalone). Developed on Windows with a Visual Studio solution;
`CMakeLists.txt` builds it on Linux and macOS (see Building).
README.md has the user-facing guide and the file overview.

## Code structure

- `Source/Parameters.h`: every parameter ID (`ParamID::`) and menu choice list (`Waveform`, `LfoShape`, `LfoTarget`).
  Always use these constants, never string literals or bare menu indices.
- `Source/SwitchParameter.h`: on/off parameters; use it instead of `juce::AudioParameterBool`, which can report a value
  between off and on to the host after a project is loaded (pluginval fails on that, with some random seeds only).
- `Source/ParameterLayout`: `createParameterLayout()`, every parameter's range, default and value text, in one function per
  section, grouped by release. The order is fixed (hosts may go by position): new ones go at the end.
- `Source/PluginProcessor`: the audio entry point.
- `Source/DSP/`: sound generation (`Arpeggiator`, `NorthlightSynthesiser`, `SynthVoice`, `VoiceModulation`, `Oscillator`, `Lfo`, `LfoClock`, `VoiceFilter` (drive into
  two `Svf` stages, 12/24 dB; takes out the constant offset Drive gives a lopsided wave), `Svf` (JUCE's TPT state-variable math, with coefficients shared between filters), `Envelope`, which is `juce::ADSR` for the
  Linear curve and `AnalogEnvelope` for the Analog one). A `SynthVoice` plays up to 8 unison copies (oscillators +
  filter each), plus one sub-oscillator and the Noise knob's noise (sharing one filter, centred, never copied), into a stereo voice buffer; with one copy
  and Sub Mix 0 it's bit-identical to 1.2.0. Osc 2 can sync to, ring modulate and FM Osc 1: `SynthVoice::getOscillators()`
  (FM moves Osc 1's phase, never its pitch; with all three off the sound is bit-identical to 1.3.1). All voices read their parameters from one shared `VoiceParameters`
  (owned by the processor). `VoiceModulation` (one per voice) is what moves a note: both LFOs and their targets, glide, pitch wheel,
  vibrato and pitch envelope; `getNextSample()` gives the result per sample. The filter envelope and Key Track are added in `SynthVoice::getNextCutoff()`. Voice Spread offsets are drawn
  once from the voice's index (reproducible). Voice Drift is a `Drift` per oscillator (two per copy; the sub follows copy 0's Osc 1), a slow
  random pitch wander that runs on between notes, also seeded from the voice's index. The two LFOs (`numLfos`) run the same code; `NorthlightSynthesiser` owns an
  `LfoClock` per LFO (speed, and the shared position for Free, locked to the song position with Sync).
  `NorthlightSynthesiser` (a `juce::Synthesiser`) does the voice modes: Poly is JUCE's own note handling;
  Mono/Legato use voice 0 with a note stack and pass a `SynthVoice::NoteStart` (continue/retrigger/glide)
  before `startVoice()`. Glide lives in `VoiceModulation`. Effects go in `DSP/Effects/` (`Chorus`, `Delay`, `Reverb`).
  `Arpeggiator` sits between the incoming MIDI and the synth in `processBlock`: off, it returns the MIDI untouched; on, it keeps
  the keys (and the sustain pedal) and sends one note at a time, on the song position with Sync while the host plays.
  `EffectChain` owns the effects, reads their parameters, runs them in order (chorus → delay → reverb) from `processBlock`
  after the synth and before Gain, and sums their tails for `getTailLengthSeconds()`. A new effect is added there.
- `Source/GUI/`: the editor and its components (`Panel`, `ArpeggiatorStrip` (the row above the keyboard), `PresetBar`, `Knob`, `Menu`, `Switch`, `Wheel`, `DarkLookAndFeel`).
  `PluginEditor::createPanels()` builds the panels row by row; a `Panel` owns its knobs, menus and waveform pictures,
  lays them out as columns, and dims knobs that do nothing (`dimUnless`).
  The editor lays everything out at a fixed design size on a canvas component and scales the canvas to the window
  (resizable, fixed aspect ratio; the scale is the `editorScale` property of the plugin state, never in presets).
- `Source/Presets/`: `PresetManager` (load/save) and `FactoryPresets.cpp` (built-in presets).
- `Resources/`: the standalone app icon (`Northlight.ico`, compiled in by `Northlight.rc`), drawn by `MakeIcon.ps1`:
  edit and rerun the script instead of editing the .ico.

Conventions:
- One class per `.h`/`.cpp` pair, named after the class. Header-only only for small or per-sample code.
- Includes are written from `Source/`: `#include "DSP/SynthVoice.h"`.
- A reusable GUI part or DSP block gets its own file instead of growing the editor or voice.
- New source files must be added to both `Northlight.vcxproj` (ItemGroup "Project source")
  and `Northlight.vcxproj.filters` (with the matching DSP/GUI/Presets filter). CMake finds them by itself.
- Code must also compile with GCC and Clang: no Windows-only APIs, and MSVC-only `#pragma`s go
  inside `#if JUCE_MSVC`.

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
- Version hints follow the releases: parameters in 1.0.0 (tag `v1.0.0`) have hint 1, those added in
  1.1.0 (tag `v1.1.0`) hint 2, in 1.2.0 hint 3, in 1.3.0 hint 4 (1.3.1 added none), in 1.4.0 hint 5, in 1.5.0 hint 6. Parameters for the next release get hint 7 in
  `ParameterID { id, 7 }` (8 after that release, and so on); existing ones keep their hint. Hosts use it to keep automation stable.
- Version number: `JucePlugin_Version`, `JucePlugin_VersionString` and `JucePlugin_VersionCode`
  (0xMMmmpp) in `Northlight.props`. Bump all three, and tag the commit `vX.Y.Z`, when the user makes a release.
  Pushing the tag makes the workflow create a draft GitHub release with the Windows, Linux and macOS zips;
  then write the notes (`gh release edit vX.Y.Z --notes-file ...`) and publish it (`--draft=false`) when the user says so.
- Delay, reverb or anything else that rings on after the input stops: `getTailLengthSeconds()` in
  `PluginProcessor.h` must return the longest possible tail, or hosts cut it off.
- Factory presets list only the values they change; the rest load as defaults. They may be re-voiced to use new
  features (the user's decision): DAW projects and user presets store their own values, so they keep their sound.
  The DAW sees them as programs in list order, so new ones always go at the end of the list;
  their `PresetCategory` (in `FactoryPresets.h`) puts them in the right submenu of the preset menu.
  Presets modified by Lukas Lundh have the category `lukas` (the submenu Lukas Lundh Presets), whatever their sound.

## Adding a parameter

1. `ParamID` constant in `Parameters.h` (plus an enum + names if it's a menu).
2. Add it to `ParameterLayout.cpp`, in a function under the coming release (at the end of the list).
3. Read it where it's used: fetch its pointer once with `getRawParameter (state, ParamID::...)` (in `Parameters.h`),
   e.g. in `VoiceParameters` (for the voice) or the `EffectChain` constructor.
4. Add it to `getLines()` in `Tests/PresetTool.cpp` (and a menu's choices to `getMenus()`), so presets using it can be converted.
5. Add its control to its panel in `PluginEditor::createPanels()` and update the README's section for that panel.

## Building

MSBuild from VS 2026 (also the VS Code tasks in `.vscode/tasks.json`):

    "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" Northlight.slnx /m /p:Configuration=Debug /p:Platform=x64 /v:minimal /nologo

Build after every change and keep it free of warnings. The standalone app must be closed before
building, or linking the .exe fails. Output: `bin\<Config>\Standalone\Northlight.exe` and `bin\<Config>\VST3\`.

CMake build (Linux, macOS; also works on Windows, output in `build/`, not in git):
- `CMakeLists.txt` takes the source files from `Source/` and `Tests/` by folder, and reads plugin name, codes,
  version, JUCE modules and `JUCE_*` flags from `Northlight.props`. Change those in the props file only;
  a new JUCE module goes in as a `JUCE_MODULE_AVAILABLE_<module>=1` line there.
- On Windows: `cmake -B build` then `cmake --build build --config Debug` (cmake.exe is in
  `C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\`).
  In Git Bash, set `MSYS_NO_PATHCONV=1` before passing `/v:minimal` style MSBuild options after `--`.
- `.github/workflows/build.yml` builds and runs the tests with CMake on Linux and Windows on each push to main, and on
  macOS too for release tags, pull requests and runs started by hand (GitHub often has no free macOS machine, and then
  reports the run as failed: rerun it with `gh run rerun <id> --failed`).
  After a push, check that run (`gh run list`, `gh run view --log-failed`): it is the only check of the
  Linux and macOS builds, since they can't be built on this PC.
  Before tagging a release, run it by hand on main (`gh workflow run build.yml --ref main`) and wait until macOS passes.
  macOS uses Apple Silicon machines: the Intel ones (`macos-15-intel`) are too slow for the CPU test (tried 2026-12-29).
- `JUCE/` is JUCE 9.0.6 as released, minus `examples/`, `docs/`, the top-level text files except LICENSE.md, and `extras/` other than `extras/Build`
  (which JUCE's CMake needs). Don't edit files in it; to update JUCE, replace those folders from the new release.

## Unit tests

`Northlight_Tests.vcxproj` builds `bin\<Config>\Tests\Northlight_Tests.exe`, a console app using `juce::UnitTest`
that links the same Northlight library as the plugin. Tests live in `Tests/`, one file per area:
- `PresetTests.cpp`: factory preset values within range, categories (only Init in Init, none empty); every preset rendered (chord held until its slowest envelope peaks; no NaN, not silent,
  no clipping, silent after release, also for short notes);
- `StateTests.cpp`: user preset save/load/delete (in a temp folder, never the real one), menu order and previous/next, plugin state round-trip,
  copying presets from the pre-1.3.1 folders to Documents/Northlight/Presets (once, never overwriting);
- `DspTests.cpp`: `Oscillator` and `Lfo` (range, frequency, DC offset, pulse width, reset).
- `VoiceModeTests.cpp`: Poly/Mono/Legato (note stack, retrigger, no clicks, sustain pedal, mode changes
  with notes held, voice stealing without a click) and Glide (timing, legato-only glide, poly glide),
  measured from the processor's output.
- `FilterTests.cpp`: filter types (which harmonics pass), Slope (24 dB twice as steep, band-pass level, resonance,
  no click when switched), the Resonance knob (0-100 % over Q 0.707-5, presets load unchanged), Drive (harmonics, fades in from clean, no level boost, no constant offset) and Velocity -> cutoff.
- `TestHelpers.h` has `Recorder` (plays notes through the processor, records) and `Recording` (pitch, tone level,
  peak and click measurements) for tests that listen to the output.
- `ChorusTests.cpp`: `Chorus` on its own (mix 0 untouched, delay, stereo width, tail), the I/II/I+II modes (sweep rate and
  range, knobs ignored, I/II sweep L against R (still a chorus in mono), I+II mono, duller wet, loud input undistorted, mode switch without clicks, tail) and in the synth.
- `DelayTests.cpp`: `Delay` (mix 0 untouched, echo timing, feedback, ping-pong, Tone, stability, tail, smooth time changes).
- `ReverbTests.cpp`: `Reverb` (mix 0 untouched, width, Size, no runaway, tail, Size 50 % identical to 1.0.0,
  level about constant across Size/Damping) and `EffectChain` (reported tail, Mix 0 changes nothing).
- `AmpTests.cpp`: Amp Velocity (100 % = 1.0.0 behaviour, 0 % = full level, in between).
- `PitchEnvTests.cpp`: Pitch envelope (off at Amount 0, start offset and Decay timing, negative Amount,
  legato notes don't restart it, Attack, the targets Osc 2 and FM) and the LFO targets Osc 2 Pitch and FM.
- `SyncTests.cpp`: Tempo sync (note lengths, LFO cycle and delay echo time at the host's tempo or 120 BPM without one,
  reported delay tail).
- `LfoModTests.cpp`: LFO 2 (off by default, same as LFO 1, adding up), Fade In, Free (shared clock, song position with Sync),
  the target Pan and the random shapes when following a clock.
- `EnvelopeTests.cpp`: `AnalogEnvelope` (stage timing, Polysix-like curve, no jumps), `Envelope` (Linear = `juce::ADSR`
  sample for sample, a curve change waits for silence), and in the synth: Analog amp/filter curves and Key Track.
- `UnisonTests.cpp`: Unison (one copy = mono and unaffected by Detune/Width, detune in cents, width, loudness,
  Voices changes wait for the next note, Legato without clicks, a full chord) and Voice Spread (range, reproducible);
  prints the CPU load of the worst case (16 notes x 8 copies) and checks it in Release builds
  (under 50 % of a core; in the GitHub build, whose shared machines are slower, only under 100 %).
- `SubOscTests.cpp`: the sub-oscillator (Mix 0 = unchanged, octave and level against Osc 1, square harmonics,
  not copied by Unison and centred, follows pitch bend, no click when Sub Mix is turned up).
- `OscModTests.cpp`: Osc 2 Sync (Osc 1's pitch, band-limited restart), Ring (sum and difference), FM (textbook sidebands, in tune
  also with Sync), no constant offset, no clicks, bounded with every waveform and note.
- `ArpeggiatorTests.cpp`: `Arpeggiator` on its own (off = MIDI untouched, modes, Range, speed in any block size, Gate, on the beat in a
  song also after jumps and loops, Hold, sustain pedal, random actions without hanging notes) and switched on and off in the synth.
- `DriftTests.cpp`: `Drift` on its own (range, speed, no jumps, same in any block size) and Voice Drift in the synth (0 = in tune,
  at most 10 cents, moves during a note and on between notes, both oscillators and the voices apart, sub with Osc 1, reproducible).
- `NoiseTests.cpp`: the Noise knob (0 = unchanged, as loud as the Noise waveform, filtered, centred and not copied by Unison,
  different in each voice, no click when turned up).
- `RenderTool.cpp` is not a test: `Northlight_Tests.exe --render <preset|init> <file.mid> <out.wav> [paramID=value ...]`
  plays a MIDI file through a preset (factory preset name, .xml or .vstpreset) into a 48 kHz WAV, for comparing
  with recordings or hearing a preset before and after re-voicing.
- `PresetTool.cpp` isn't one either: `Northlight_Tests.exe --preset-to-cpp <preset> [category]` prints a preset (the name of one saved in
  Northlight, .xml, .vstpreset or factory preset) as an entry for `FactoryPresets.cpp`: only values that differ from the defaults,
  with the enum names. Use it for new factory presets, then add a comment. Both tools read presets with `PresetLoader`.
- `PresetToolTests.cpp`: every parameter and menu choice has its name in `PresetTool.cpp` (a new one must be added there), the format, all factory
  presets keep their values, reading a saved preset.

Run them (Debug, so assertions are on) after every change; exit code 0 and "ALL TESTS PASSED" = pass:

    bin\Debug\Tests\Northlight_Tests.exe              (or a category: Presets, State, DSP, Voice)

New DSP blocks get their own tests in `Tests/`; new test files go in `Northlight_Tests.vcxproj`.
A failing test is a finding: fix the code (or ask the user about sound/level decisions), don't loosen the test to pass.
Factory presets must keep headroom: a 4-note chord at full velocity peaks below 0 dBFS.
They are also about equally loud: set Gain so the loudest 400 ms (K-weighted) of normal playing is about -16 LUFS (chord C3 C4 E4 G4 or
lead line at velocity 100; basses about -17), as far as the headroom allows. Drums, too short for that measure, are set by the peaks of single hits.

## Testing with pluginval

After each feature, run pluginval on the Release VST3 and fix anything it reports:

    & "$env:USERPROFILE\Tools\pluginval.exe" --strictness-level 10 --validate-in-process --output-dir "bin\pluginval" "bin\Release\VST3\Northlight.vst3"

Exit code 0 and "SUCCESS" at the end means it passed; the reports land in `bin\pluginval\` (not in git).
Takes about 15 s. The "Skipping vst3 validator" note is expected (Steinberg's separate validator isn't installed).
pluginval (https://github.com/Tracktion/pluginval/releases, Windows zip) is at `%USERPROFILE%\Tools\pluginval.exe`,
outside the repo. If it's missing, ask the user to install it rather than downloading it.
The GitHub build also runs pluginval (v1.0.4, same strictness) on the VST3 on every system it builds, and the AU on
macOS; the local run is still the check before pushing.

## Working with the user

- Commit and push only when asked. Never commit `.vscode/`.
- Keep README.md in step with features (one section per panel, knob ranges; the README has no list of factory presets).
