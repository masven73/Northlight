# Northlight (JUCE)

A polyphonic synth (8 voices, or mono/legato with glide) for Windows, as a VST3 plugin and a standalone app
(with ASIO support). Two oscillators, a low-, high- or band-pass filter with drive and its own envelope, an LFO,
chorus, delay and reverb, presets, and a dark UI with an on-screen keyboard and pitch/mod wheels.

![Northlight with the Fat Bass preset](docs/screenshot.png)

## Download
Ready-built versions for Windows (64-bit) are on the [Releases page](https://github.com/masven73/Northlight/releases):
- **VST3:** unzip `Northlight-<version>-Windows-VST3.zip` and copy the `Northlight.vst3` folder to
  `C:\Program Files\Common Files\VST3\`, then rescan plugins in your DAW.
- **Standalone:** unzip `Northlight-<version>-Windows-Standalone.zip` and run `Northlight.exe`.

Nothing else needs installing. The files aren't code-signed, so Windows SmartScreen may warn the first time
you run the standalone ("More info" > "Run anyway").

## Controls
The window has three rows of panels: the sound source (Osc 1, Osc 2, Amp Envelope, Voice), its shaping
(Filter, Filter Envelope, LFO), and the wheels, effects and output (Wheels, Chorus, Delay, Reverb, Output).
The Wheels panel sits right above the on-screen pitch and mod wheels it sets up.
The effects run in that order after the synth: chorus → delay → reverb → Gain.

### Osc 1
- **Waveform** (menu with a picture of the wave): Sine, Saw, Square, Triangle, Pulse or Noise.
  Saw, Square, Triangle and Pulse are anti-aliased.
- **Width**: pulse width, 5–95 %. Only active when the waveform is Pulse.

### Osc 2
Mixed in with Osc 1. It is silent until you turn up Mix.
- **Waveform**: same choices as Osc 1.
- **Width**: Osc 2's own pulse width. Only active when Osc 2 plays Pulse.
- **Octave**: −2 to +2 octaves.
- **Semi**: −12 to +12 semitones (e.g. +7 for a fifth).
- **Detune**: −50 to +50 cents. A few cents give a fat, chorus-like sound.
- **Mix**: 0 % = only Osc 1, 100 % = only Osc 2.

### Amp Envelope
- **Attack**, **Decay**, **Sustain**, **Release**: the volume envelope of each note.
- **Velocity**: how much velocity sets the volume, 0–100 %. At 100 % (the default) soft notes are quiet
  and hard notes loud; at 0 % every note plays at full level, like an organ. Takes effect from the next note.

### Voice
How notes are played.
- **Mode**:
  - **Poly**: up to 8 notes at once (chords).
  - **Mono**: one note at a time. The newest key sounds; let it go and the key you're still holding
    sounds again. Every note restarts the envelopes.
  - **Legato**: like Mono, but a note played while another key is held only changes the pitch: no new
    attack, and it glides. A detached note (no key held) attacks again and doesn't glide.
    Play overlapping notes for slides, separate notes for plucks: the classic acid bass line technique.
- **Glide**: Off up to 2 s. The time the pitch takes to slide to a new note, the same for any interval.
  In Poly each voice slides from the note it played last, so chords slide into the next chord.

### Filter
A resonant filter (12 dB per octave), with drive in front of it.
- **Type**:
  - **Low-pass**: removes the highs above the cutoff. The usual synth filter: lower is darker.
  - **High-pass**: removes the lows below the cutoff. For thin, airy sounds, or to keep a pad out of the bass.
  - **Band-pass**: keeps only a band around the cutoff, for nasal, vocal or telephone-like sounds.
- **Cutoff**: 20 Hz – 20 kHz.
- **Resonance**: emphasis around the cutoff frequency.
- **Env Amount**: how far the filter envelope moves the cutoff, −5 to +5 octaves.
  Negative values sweep the cutoff down instead of up. (The envelope, LFO and Velocity move the
  cutoff the same way for every type.)
- **Drive**: saturation before the filter, 0–100 %. Thickens and roughens the sound, from a little warmth
  to heavy distortion. It doesn't make notes louder than full level, but quiet parts come up, so
  the sound gets denser. Drive comes after velocity, so harder notes drive harder.
- **Velocity**: how much softer notes close the filter, 0–100 %. The Cutoff knob is where the hardest
  notes play; at 100 % the softest notes play up to 4 octaves darker. At 0 % velocity only sets the volume.

### Filter Envelope
- **Attack**, **Decay**, **Sustain**, **Release**: the cutoff envelope of each note
  (has no effect while Env Amount is 0).

### LFO
A low-frequency oscillator that restarts with every note.
- **Shape**: Sine, Triangle, Saw, Square or Random (a new random value each cycle).
- **Target**: what it modulates:
  - Cutoff (up to ±4 octaves): wobble.
  - Pitch (up to ±12 semitones).
  - Volume: tremolo.
  - Pulse Width (up to ±45 %): PWM. Affects both oscillators when they play Pulse.
- **Rate**: 0.05–20 Hz.
- **Depth**: 0 % turns the LFO off.

### Wheels
- **Bend**: pitch wheel range, 1–24 semitones.
- **Vib Rate**: vibrato speed for the mod wheel, 1–12 Hz.

### Chorus
A stereo chorus: it mixes in a copy delayed by 2–12 ms, with the delay swept by a slow LFO.
The left and right sides sweep in opposite directions, which makes the sound wide.
- **Rate**: sweep speed, 0.1–5 Hz.
- **Depth**: how far the delay sweeps. 0 % gives a fixed delay (no movement).
- **Mix**: 0 % turns the chorus off, around 50 % is the classic chorus sound, 100 % is only the
  delayed copy (pitch wobble without the dry sound).

### Delay
Echoes with feedback. Each echo goes through a low-pass filter, so the repeats get darker as they fade,
like a tape or analog delay.
- **Mode**: Stereo (each side echoes itself; the synth's echoes stay centred) or Ping-Pong (the echoes
  bounce left, right, left, ...).
- **Time**: time between echoes, 10 ms – 2 s. Turning it while echoes play glides their pitch.
- **Feedback**: how much of each echo comes back as the next one, 0–90 %. 0 % gives a single echo.
- **Tone**: low-pass cutoff for the echoes, 500 Hz – 20 kHz. Lower is darker.
- **Mix**: 0 % turns the delay off. Up to 50 % the dry sound stays at full level while the echoes fade in;
  at 50 % both are at full level; above that the dry sound fades out, until 100 % is echoes only.

### Reverb
A room reverb (JUCE's Freeverb), with its level compensated for room size: Mix gives about the same
amount of reverb whatever the Size (on its own, Freeverb gets about 10 dB louder from the smallest to the
largest room). Size 50 % sounds exactly as in version 1.0.0.
- **Size**: room size, from a small room to a long hall.
- **Damping**: how quickly the high frequencies die away. More damping gives a darker, softer room.
- **Mix**: works like the delay's Mix: 0 % off, 50 % full dry plus full reverb, 100 % reverb only.

A long, loud sound still builds up in the reverb, so lower Gain if the output clips.

### Output
- **Gain**: master volume, −48 to 0 dB. Comes after the effects.

### Keyboard and wheels
- The on-screen keyboard (C2–C7) plays notes with the mouse.
- The **pitch wheel** bends notes and springs back to the centre.
- The **mod wheel** adds vibrato. Double-click it to reset it.
- The on-screen wheels send the same MIDI messages as a hardware controller's wheels, and move
  along when you use the wheels on your MIDI keyboard.

## Presets
The menu in the header lists the factory presets and your own presets. `<` / `>` step through them,
**Save** stores the current settings as a user preset, and **Delete** removes the selected user preset.

Factory presets:
- **Basics:** Init, Plucky Bass, Acid Bass, Sub Bass, Soft Pad, Bright Lead, Downsweep, Flute,
  Chip Lead, Shaker, Wind Sweep.
- **Two oscillators:** Supersaw Lead, Fat Bass, Fifths Pad, Breathy Flute, Organ, Pulse Pad.
- **LFO:** Wobble Bass, Tremolo Organ, PWM Strings, Random Bleeps, Airy Pad, Vocal Lead.

Airy Pad uses the high-pass filter (it floats above a bass line), and Vocal Lead the band-pass filter with a
slowly moving, vowel-like peak. All the others use the low-pass filter.

Effects used by the presets:
- **Chorus:** Soft Pad, Fifths Pad, Pulse Pad, PWM Strings, Supersaw Lead, Airy Pad.
- **Delay** (ping-pong): Bright Lead, Supersaw Lead, Chip Lead, Random Bleeps, Vocal Lead.
- **Reverb:** Soft Pad, Fifths Pad, Pulse Pad, PWM Strings, Wind Sweep, Bright Lead, Supersaw Lead,
  Flute, Breathy Flute, Airy Pad, Vocal Lead.

The basses, Shaker, the organs and Downsweep stay dry.

Voice modes used by the presets (all others are Poly):
- **Mono:** Fat Bass, Chip Lead, and Bright Lead (with a 40 ms glide).
- **Legato:** Acid Bass (60 ms glide), Wobble Bass (80 ms), Supersaw Lead (100 ms), Vocal Lead (70 ms),
  Breathy Flute (40 ms), and Flute (no glide: overlapping notes are slurred without a new attack).

Play overlapping notes on the Legato presets to hear the slides.

Drive and Velocity used by the presets:
- **Drive:** Acid Bass, Wobble Bass, Bright Lead, Vocal Lead.
- **Velocity** (play harder for a brighter sound): Plucky Bass, Acid Bass, Fat Bass, Vocal Lead.

User presets are XML files in `%APPDATA%\Northlight\Presets` (shared by the app and the VST3).
Factory presets are defined in `Source/Presets/FactoryPresets.cpp`; in a DAW they also appear as programs.

## Files
A minimal Visual Studio 2026 solution without CMake. JUCE 9.0.6 (only the modules needed) is in `JUCE/modules`.

- `Northlight.slnx`: the solution
- `Northlight.vcxproj`: static library with the synth code and JUCE (compiled once)
- `Northlight_Standalone.vcxproj`: standalone app (.exe), links Northlight
- `Northlight_VST3.vcxproj`: VST3 plugin, links Northlight
- `Northlight_Tests.vcxproj`: unit tests (console app), links Northlight
- `Northlight.props`: settings shared by all of them (plugin name, codes, JUCE flags)
- `Source/`: the synth code
  - `Parameters.h`: every parameter ID and menu choice list, shared by all the other files
  - `PluginProcessor`: defines the parameters and runs the synth
  - `DSP/`: the sound. `NorthlightSynthesiser` hands notes to the voices (Poly, Mono, Legato);
    `SynthVoice` is one playing note (oscillators, filter, envelopes, modulation, glide),
    built from `Oscillator.h` and `Lfo.h`; `Effects/` has the effects after the synth (`Chorus`, `Delay`,
    `Reverb`) and `EffectChain`, which runs them in order and reads their parameters
  - `GUI/`: the window. `PluginEditor` lays out the panels; `PresetBar`, `Knob`, `Menu` and `Wheel` are its parts;
    `DarkLookAndFeel.h` has the colours and knob drawing
  - `Presets/`: `PresetManager` loads and saves presets; `FactoryPresets.cpp` holds the built-in ones
- `Tests/`: the unit tests (presets, saved state, oscillator, LFO, voice modes and glide, filter, amp velocity, chorus, delay and reverb)
- `docs/`: pictures for this README (`screenshot.png`)

Includes are written from `Source/`, e.g. `#include "DSP/SynthVoice.h"`. Add new source files to
`Northlight.vcxproj` (ItemGroup "Project source") and to the matching filter in `Northlight.vcxproj.filters`,
or via Add > Existing Item on that project in Visual Studio.

## Building
1. Install Visual Studio 2026 with "Desktop development with C++".
2. Open `Northlight.slnx`, choose Debug/Release x64 and build.
   Set `Northlight_Standalone` as the startup project to test directly.

From the command line (Developer PowerShell for VS 2026):

    msbuild Northlight.slnx /m /p:Configuration=Release /p:Platform=x64

## Tests
The solution also builds `bin/<Config>/Tests/Northlight_Tests.exe`. Run it after a change: it checks every
factory preset (values in range, renders without blowing up, clipping or hanging notes), saving and loading
presets and plugin state, the oscillator, LFO and effects, the voice modes and glide, the filter types, drive and velocity, and amp velocity. "ALL TESTS PASSED" and exit code 0 means everything passed.
Pass a category to run only part of it: `Northlight_Tests.exe Presets` (or `State`, `DSP`).

## Output
- `bin/<Config>/Standalone/Northlight.exe`
- `bin/<Config>/VST3/Northlight.vst3/`: copy the whole folder to `C:\Program Files\Common Files\VST3\`

Release builds link the C++ runtime in (`/MT`, set in `Northlight.props`), so they run on any 64-bit
Windows PC without the Visual C++ Redistributable. Debug builds still use the runtime DLLs.

## Version history

**1.1.0**
- Voice modes Poly, Mono and Legato, and Glide (Voice panel).
- Filter types Low-pass, High-pass and Band-pass; Drive and Velocity in the Filter panel.
- Velocity in the Amp Envelope panel: how much velocity sets the volume.
- Reverb keeps about the same level across Size; Size 50 % sounds as in 1.0.0.
- New presets Airy Pad and Vocal Lead, and several presets updated to use the new features.
- Projects and user presets saved with 1.0.0 load with the same settings, and the new controls default to
  1.0.0's sound. Only a reverb with Size other than 50 % changes a little in level.

**1.0.0**: first release.

## ASIO (standalone)
Options > Audio/MIDI Settings > Audio device type: ASIO, then pick your driver (e.g. Yamaha Steinberg USB ASIO).

## License
Copyright (C) 2026 Mathias

Northlight is free software: you can redistribute it and/or modify it under the terms of the
GNU Affero General Public License as published by the Free Software Foundation, version 3 or (at your option)
any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See [LICENSE](LICENSE) for the
full text.

Northlight is built with [JUCE](https://juce.com) (used under its AGPLv3 option; see `JUCE/LICENSE.md`)
and the Steinberg SDKs that come with it: the VST3 SDK (MIT licence) and the ASIO SDK (used under its GPLv3
option; see `JUCE/modules/juce_audio_devices/native/asio/LICENSE.txt`).
