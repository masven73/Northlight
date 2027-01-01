# Northlight (JUCE)

[![Build](https://github.com/masven73/Northlight/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/masven73/Northlight/actions/workflows/build.yml)

A polyphonic synth (16 voices, or mono/legato with glide) for Windows, macOS and Linux, as a VST3 plugin
(also an Audio Unit on macOS) and a standalone app (with ASIO support on Windows). Two oscillators and a
sub-oscillator, unison up to 8 copies per note, a low-, high- or band-pass filter with drive and its own
envelope, two LFOs, an arpeggiator, chorus, delay and reverb, presets, and a dark UI with an on-screen keyboard and pitch/mod wheels.

![Northlight 1.5.0 with the Night Drive Arp preset](docs/screenshot.png)

## Download
Ready-built versions are on the [Releases page](https://github.com/masven73/Northlight/releases).
Nothing else needs installing. After installing the plugin, rescan plugins in your DAW.

**Windows** (64-bit):
- **VST3:** unzip `Northlight-<version>-Windows-VST3.zip` and copy the `Northlight.vst3` folder to
  `C:\Program Files\Common Files\VST3\`.
- **Standalone:** unzip `Northlight-<version>-Windows-Standalone.zip` and run `Northlight.exe`.

Older DAWs from before about 2018 (for example Cubase 8) don't recognise a VST3 plugin that is a folder.
If Northlight doesn't show up in one, copy only the file `Northlight.vst3\Contents\x86_64-win\Northlight.vst3`
from the zip to `C:\Program Files\Common Files\VST3\` instead of the whole folder.

The files aren't code-signed, so Windows SmartScreen may warn the first time you run the standalone
("More info" > "Run anyway").

**macOS** (11 or later, Apple Silicon and Intel):
- **VST3:** unzip `Northlight-<version>-macOS-VST3.zip` and copy `Northlight.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
- **AU** (Logic, GarageBand): unzip `Northlight-<version>-macOS-AU.zip` and copy `Northlight.component` to
  `~/Library/Audio/Plug-Ins/Components/`.
- **Standalone:** unzip `Northlight-<version>-macOS-Standalone.zip` and move `Northlight.app` to Applications.

The files aren't signed by Apple, so macOS blocks them at first. Remove the download flag once in Terminal,
for each file you installed, e.g. `xattr -cr ~/Library/Audio/Plug-Ins/VST3/Northlight.vst3`
(likewise for the `.component` and `/Applications/Northlight.app`).

**Linux** (64-bit Intel/AMD, distributions from about 2022 on: Ubuntu 22.04, Debian 12, Fedora 36 or newer):
- **VST3:** unzip `Northlight-<version>-Linux-VST3.zip` and copy `Northlight.vst3` to `~/.vst3/`.
- **Standalone:** unzip `Northlight-<version>-Linux-Standalone.zip` and run `./Northlight`.

The macOS and Linux versions are new in 1.2.0 and built automatically; they haven't been tried on a real Mac
or Linux PC yet. Please report anything that doesn't work in [Issues](https://github.com/masven73/Northlight/issues).

To check that a download is complete and unchanged, compare it with `SHA256SUMS.txt` on the release page:
`sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux), `shasum -a 256 -c SHA256SUMS.txt --ignore-missing` (macOS),
or `Get-FileHash <file>.zip` in PowerShell (Windows) and compare the number with the file's line.

## Controls
The window has four rows of panels, in the order the sound flows: the sound sources (Osc 1, Sub + Noise, Osc 2, Unison),
the filter and the envelopes that move it and the pitch (Filter, Filter Envelope, Pitch Envelope), the volume's envelope
and the LFOs (Amp Envelope, LFO 1, LFO 2), and how notes are played, the effects and the master volume (Voice, Chorus,
Delay, Reverb, Output).
Drag the window's corner to make it bigger or smaller (60 to 160 %); everything scales together, and a DAW project
remembers the size.
The effects run in that order after the synth: chorus → delay → reverb → Gain.

### Osc 1
- **Waveform** (menu with a picture of the wave): Sine, Saw, Square, Triangle, Pulse or Noise.
  Saw, Square, Triangle and Pulse are anti-aliased.
- **PW**: pulse width, 5–95 %. Only active when the waveform is Pulse.

### Sub + Noise
The sub-oscillator plays under Osc 1, like the sub-octave on classic analog synths: a solid low end for basses
without giving up Osc 2. It follows Osc 1's pitch (glide, bends, vibrato, LFO and pitch envelope), runs through the
filter, starts every note at the same point in its cycle, and is never copied by Unison: there is one per note, in the
centre, so the low end stays solid however many copies play.
- **Wave**: Square or Sine.
- **Octave**: −1 or −2 octaves below Osc 1.
- **Mix**: the sub's level, added to Osc 1 and Osc 2. 0 % = off (the default), 100 % = as loud as Osc 1.
- **Noise**: noise added to the oscillators, so you don't have to use one of them for it. 0 % = off (the default),
  100 % = as loud as Osc 1 with the Noise waveform. It goes through the filter and the amp envelope with the rest of the sound: a few percent
  give breath to a flute or air to a pad, more makes the tick of a pluck or the rattle of a snare. A nearly closed filter
  hides it. One noise per note, in the centre, also with Unison.

### Osc 2
Mixed in with Osc 1. It is silent until you turn up Mix.
- **Waveform**: same choices as Osc 1.
- **PW**: Osc 2's own pulse width. Only active when Osc 2 plays Pulse.
- **Octave**: −2 to +2 octaves.
- **Semi**: −12 to +12 semitones (e.g. +7 for a fifth).
- **Detune**: −50 to +50 cents. A few cents give a fat, chorus-like sound.
- **Mix**: 0 % = only Osc 1, 100 % = only Osc 2.
- **Ring**: ring modulation. Fades Osc 2 into Osc 1 × Osc 2 (100 % = only the product), for bells and metallic sounds.
  Heard through Mix.
- **FM**: Osc 2 modulates Osc 1's frequency, from a slight edge to electric pianos, bells and growling basses. It is
  heard on Osc 1, so it works with Mix at 0 % too. Osc 2's Octave and Semi set the character; the note stays in tune.
- **Sync** (switch in the panel's title): hard sync. Osc 2 starts its cycle over with every cycle of Osc 1, so it keeps
  Osc 1's pitch, and Octave, Semi and Detune change its tone instead: the classic sync lead. Heard through Mix.

### Unison
Plays several copies of the oscillators for every note, detuned and spread in stereo: supersaws, wide pads
and thick basses.
- **Voices**: how many copies of the oscillators each note plays, Off (one) to 8. Each copy has its own
  filter. More copies sound thicker and, with Width, wider; the level stays about the same. Works in every Mode
  (in Mono it's the classic "unison" of an analog polysynth: all voices on one note). A change applies from the next
  note. Up to 16 notes still play at once.
- **Detune**: 0–50 cents. The copies are spread evenly in pitch, the outermost this far below and above the note.
  A few cents give a slow, warm movement; 15–30 cents a supersaw. Only with 2 or more Voices.
- **Width**: 0–100 %. How far the copies are spread across the stereo field (neighbours in pitch go to opposite
  sides). 0 % keeps them in the centre. Only with 2 or more Voices.
- **Phase**: how the unison copies start each note. **Random** (the default): each somewhere in
  its cycle, for an even, smooth sound (pads, supersaws). **Same**: all together, so they add up at the attack and in
  the low end: punchier, for basses and plucks (detuned copies then drift apart, a short "whoosh"). Random can thin
  out a bass, because copies at nearly the same pitch partly cancel each other's low end. Only with 2 or more Voices.
- **Spread**: 0–100 %. Voice spread: small fixed differences between the voices, and between the unison copies,
  like the voices of an analog synth: pitch (up to ±15 cents at 100 %), cutoff (up to ±half an octave) and
  envelope times (up to ±25 %). A little (10–20 %) makes chords and unison sound alive; at 0 % every voice is
  identical, as before 1.3.0. The differences are the same every time you play.
- **Drift**: 0–100 %. Every oscillator wanders slowly out of tune and back, each its own way (up to ±10 cents at 100 %, taking
  a few seconds per swing), like an analog synth that never stands quite still. Osc 1 and Osc 2 drift apart too, so their
  beating keeps changing. Spread is how different the voices are; Drift is how they move. 0 % is off. Works with any
  number of Voices.

### Filter
A resonant filter (12 or 24 dB per octave), with drive in front of it.
- **Type**:
  - **Low-pass**: removes the highs above the cutoff. The usual synth filter: lower is darker.
  - **High-pass**: removes the lows below the cutoff. For thin, airy sounds, or to keep a pad out of the bass.
  - **Band-pass**: keeps only a band around the cutoff, for nasal, vocal or telephone-like sounds.
- **Slope**: 12 dB per octave (soft and open, as in 1.0 and 1.1) or 24 dB (twice as steep: rounder and darker,
  like the classic analog synths; Band-pass gets narrower). Resonance works the same at both.
- **Drive**: saturation before the filter, 0–100 %. Thickens and roughens the sound, from a little warmth
  to heavy distortion. It doesn't make notes louder than full level, but quiet parts come up, so
  the sound gets denser. Drive comes after velocity, so harder notes drive harder.
- **Cutoff**: 20 Hz – 20 kHz.
- **Resonance**: emphasis around the cutoff frequency, 0–100 %. At 0 % (the default) the filter is flat up to the
  cutoff, with no peak; turning it up adds a growing peak at the cutoff.
- **Key Track**: how much the cutoff follows the note played, 0–100 %. At 0 % (the default) the cutoff stays where
  the knob is, so higher notes sound darker; at 100 % it moves an octave with each octave, so every note has the same
  tone; 50 % is in between, as on many analog synths. Middle C (C4) always plays at the Cutoff knob's value.
- **Velocity**: how much softer notes close the filter, 0–100 %. The Cutoff knob is where the hardest
  notes play; at 100 % the softest notes play up to 4 octaves darker. At 0 % velocity only sets the volume.

### Filter Envelope
- **Curve**: Linear or Analog, as in the Amp Envelope. Analog closes the filter fast right after the peak: the "bite"
  of an analog bass or pluck.
- **Attack**, **Decay**, **Sustain**, **Release**: the cutoff envelope of each note
  (has no effect while Amount is 0).
- **Amount**: how far the envelope moves the cutoff, −5 to +5 octaves.
  Negative values sweep the cutoff down instead of up. (The envelope, LFOs, Key Track and Velocity move the
  cutoff the same way for every type.)

### Pitch Envelope
Bends each note at its start: it begins away from its pitch and slides to it. Off while Amount is 0.
- **Target**: what it moves:
  - Osc 1+2 (the default): the pitch of the whole note.
  - Osc 2: only Osc 2. With its Sync on, this is the classic sync sweep.
  - FM: the FM knob, for example a bright FM attack that softens. ±48 semitones of Amount is the knob's whole way.
- **Attack**: how long the envelope takes to reach Amount, Off - 5 s. Off (the default): each note starts there.
- **Decay**: how long the slide back takes, 1 ms - 5 s. The pitch moves quickly at first, then settles.
- **Amount**: how far it goes, -48 to +48 semitones (negative = below the note). +24 with a short
  Decay gives an analog kick drum; a few semitones give toms, zaps or a brassy "blip" at the attack.

The envelope restarts with each new note; in Legato, overlapping notes keep sliding where they are.

### Amp Envelope
- **Curve**: the shape of the envelope (also in the Filter Envelope panel):
  - **Linear** (the default): straight lines, as in Northlight 1.0 to 1.2.
  - **Analog**: curved like an analog synth's envelope. Attack rises fast and rounds off at the top; Decay and
    Release fall fast at first and then slow down, so a pluck is about 6 dB down after a fifth of its Decay time
    and 20 dB down after 60 %. They still end in the set time, with no long tail. Plucks and basses sound snappier;
    the same Decay sounds shorter than with Linear. A new curve applies from the next note that starts from silence.
- **Attack**, **Decay**, **Sustain**, **Release**: the volume envelope of each note. Attack is the time to the top,
  Decay the time from there down to Sustain, Release the time from where the key was let go down to silence.
- **Velocity**: how much velocity sets the volume, 0–100 %. At 100 % (the default) soft notes are quiet
  and hard notes loud; at 0 % every note plays at full level, like an organ. Takes effect from the next note.

### LFO 1 and LFO 2
Two low-frequency oscillators with the same controls. If both have the same target, their movements add up.
- **Free** (the switch in the title line): off (the default), the LFO starts over with every note. On, it runs on by
  itself, so all notes move together, like the single LFO of a classic analog synth. With Sync on as well it follows
  the song position while the DAW plays, so it stays on the beat.
- **Shape**: Sine, Triangle, Saw Up (rises, so each cycle swells in), Square, Random (a new random value each cycle),
  Saw Down (starts at the top and falls, so each cycle hits at once and fades: for rhythms, with Volume or Cutoff) or
  Smooth Rnd (glides from one random value to the next: for slow, natural drifting).
- **Target**: what it modulates:
  - Cutoff (up to ±4 octaves): wobble.
  - Pitch (up to ±12 semitones).
  - Volume: tremolo.
  - Pulse Width (up to ±45 %): PWM. Affects both oscillators when they play Pulse.
  - Osc 2 Pitch (up to ±12 semitones): only Osc 2. With Osc 2's Sync on, it sweeps the tone and not the pitch.
  - FM (up to ±50 %): moves the FM knob. Turn FM up some, so the LFO has room both ways.
  - Pan: from side to side. 100 % goes all the way out to the left and right.
- **Sync**: Off, or a note length (1/32 to 4 bars; T = triplet, D = dotted) for one cycle at the tempo:
  the DAW's tempo, or 120 BPM in the standalone app. The cycle still restarts with every note, unless Free is on.
- **Rate**: 0.05–20 Hz.
  Dimmed while Sync is on.
- **Fade In**: how long the LFO takes to reach its Depth after a note starts, Off - 5 s. For vibrato that comes in late,
  for example. In Legato, overlapping notes don't start it again.
- **Depth**: 0 % turns the LFO off (the default for both).

### Voice
How notes are played.
- **Mode**:
  - **Poly**: up to 16 notes at once (chords), counting notes still in their release. When all are busy, the
    oldest note fades out quickly to make room.
  - **Mono**: one note at a time. The newest key sounds; let it go and the key you're still holding
    sounds again. Every note restarts the envelopes.
  - **Legato**: like Mono, but a note played while another key is held only changes the pitch: no new
    attack, and it glides. A detached note (no key held) attacks again and doesn't glide.
    Play overlapping notes for slides, separate notes for plucks: the classic acid bass line technique.
- **Glide**: Off up to 2 s. The time the pitch takes to slide to a new note, the same for any interval.
  In Poly each voice slides from the note it played last, so chords slide into the next chord.
- **Bend**: pitch wheel range, 1–24 semitones.
- **Vib Rate**: vibrato speed for the mod wheel, 1–12 Hz.

### Chorus
A stereo chorus: it mixes in a copy delayed by a few milliseconds, with the delay swept by an LFO.
- **Mode**: Classic, I, II or I+II.
  - **Classic** (the default): the delay sweeps over 2–12 ms with a sine LFO, set by Rate and Depth. The left and
    right sides sweep in opposite directions, which makes the sound wide.
  - **I**, **II** and **I+II** are modelled on the Roland Juno-60's chorus buttons (after measurements of the
    original: one triangle LFO sweeping a delay line on each side). Each side mixes its sound with its own delayed
    copy, which is a little darker, like the bucket-brigade chips of the original.
    I is a slow, gentle sweep (0.5 Hz over 1.7–5.4 ms) and II a faster one (0.86 Hz); in both, one side's delay
    grows while the other's shrinks, which makes them wide, and they still sound like a chorus in mono.
    I+II (both buttons pressed) is a fast, shallow vibrato (9.75 Hz over 3.3–3.7 ms) that sweeps both sides
    together, so it's mono, like on the original.
    Rate and Depth are fixed in these modes (dimmed); Mix still applies, and 50 % is the original's blend.
  Changing the mode while playing crossfades, so it doesn't click.
- **Rate**: sweep speed in Classic, 0.1–5 Hz.
- **Depth**: how far the delay sweeps in Classic. 0 % gives a fixed delay (no movement).
- **Mix**: 0 % turns the chorus off, around 50 % is the classic chorus sound, 100 % is only the
  delayed copy (pitch wobble without the dry sound).

### Delay
Echoes with feedback. Each echo goes through a low-pass filter, so the repeats get darker as they fade,
like a tape or analog delay.
- **Mode**: Stereo (each side echoes itself; the synth's echoes stay centred) or Ping-Pong (the echoes
  bounce left, right, left, ...).
- **Sync**: Off, or a note length (1/32 to 4 bars) for the time between echoes, at the DAW's tempo
  (120 BPM in the standalone app). Capped at 2 s, so 1 bar works down to 120 BPM. A tempo change glides the echoes.
- **Time**: time between echoes, 10 ms – 2 s. Turning it while echoes play glides their pitch.
  Dimmed while Sync is on.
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

### Arpeggiator
The strip above the keyboard. It plays the keys you hold one at a time, in steps.
- **On**: off by default. Switched on while you hold keys, it takes them over.
- **Hold**: keeps playing when you let go of the keys, until you play new ones, switch Hold off or stop the DAW. The
  sustain pedal does the same while the arpeggiator is on.
- **Mode**: Up, Down, Up+Down (the top and bottom notes are played once) or Random (never the same step twice in a row).
- **Range**: 1 to 3 octaves. The keys you hold are followed by the same notes one and two octaves higher.
- **Sync**: a note length per step, from 1/32 to 4 bars (1/16 by default), at the DAW's tempo, or 120 BPM in the standalone
  app. While the DAW plays, the steps are on the song's beat; otherwise they start with your first key. Off: the Rate
  slider sets the speed.
- **Rate**: 0.5 to 20 steps per second, when Sync is off.
- **Gate**: how long each note lasts, 5 to 100 % of a step. At 100 % the notes overlap slightly, so with Voice Mode on
  Legato they flow into each other, with Glide too.

### Keyboard and wheels
- The on-screen keyboard (C2–C7) plays notes with the mouse.
- The **pitch wheel** bends notes and springs back to the centre.
- The **mod wheel** adds vibrato. Double-click it to reset it.
- The on-screen wheels send the same MIDI messages as a hardware controller's wheels, and move
  along when you use the wheels on your MIDI keyboard.

## Presets
The menu in the header lists the factory presets, one submenu per category, and your own presets below them.
`<` / `>` step through them in menu order, **Save** stores the current settings as a user preset, and
**Delete** removes the selected user preset. **Open Preset Folder**, at the bottom of the menu, shows where user
presets are kept.

Some things to try:
- **Arpeggiator presets** (the Arp submenu): hold a chord on Juno Arp, Night Drive Arp, Falling Stars and Acid Arp (three notes low on the keyboard).
  Switch Hold on to have both hands free for the knobs.
- **Drift presets:** hold long notes on Two Saw Lead and chords on Worn Poly and Faded Tape Pad, then turn Drift down to hear what it does.
- **Legato presets** (Acid Bass, Rubber Bass, FM Growl Bass, Supersaw Lead, Two Saw Lead, Late Vibrato Lead, Rave Hoover,
  Vocal Lead, Whistle, Flute, Gimme Lead, Minimoog Lead, Portamento Lead, Moog Bass 2, Moog Bass 3,
  Laserdance Sync Lead, Portamento Lead 2): play overlapping notes to
  hear them slide (Flute, Gimme Lead and the two Moog Basses change note without a glide; Portamento Lead has the longest glide).
- **Mono presets** (Fat Bass, Reese Bass, Sub Bass, Picked Bass, Moog Bass, Sync Bass, Bright Lead, Screamer Lead, Chip Lead,
  Sync Lead, Popcorn Lead, Jive Bass, Everything Bass, Sweet Dreams Bass, Freeway Bass,
  Take On Me Lead, Dancing Lead, SH-101 Bass, Resonant Bass, Funky Bass, Synth Pop Bass,
  SH-101 Lead, Soft Lead, Axel F Bass, Axel F Lead, all the Fat Line Basses, Supersaw Bass,
  all the Classic Leads and the drums): one note at a time, like a classic monosynth.
- **Velocity:** play harder for a brighter sound on Plucky Bass, Acid Bass, Fat Bass, Rubber Bass, Picked Bass,
  Synth Brass, Vocal Lead, E-Piano, Reed E-Piano, Clav, Wah Clav, Bright Pluck, Moog Bass, SH-101 Bass, Funky Bass,
  Brass Stab, Supersaw Bass and Synth Pluck.
- **Filter types:** Analog Shaker uses the high-pass filter; Analog Snare, Vocal Lead and Wah Clav the band-pass filter.
- **Clav and Wah Clav:** short, detached notes with soft ghost notes in between, for the funk.
- **Hold the keys** on Sweep Pad (the filter opens over several seconds) and Ocean Waves (the waves come and go).
- **Echo Pluck:** play a few short notes and let the ping-pong echo make the pattern.
- **Popcorn Lead:** short, detached notes around C5 and above, for the bouncy 70s melody it's named after.
- **Jump Brass:** big chords in the middle of the keyboard, held for a beat or two, for the sound of the 80s rock anthem.
- **Africa Brass:** the softer side of 80s synth brass: hold chords and hear the filter swell open, then slowly close.
- **Song-inspired presets:** Popcorn Lead, Africa Brass, Take On Me Lead, Dancing Lead, Gimme Lead,
  Jive Bass, Everything Bass, Sweet Dreams Bass, Freeway Bass, Axel F Lead,
  Turquoise Keys and Respect Keys follow Syntorial's preset recipes for classic songs
  (with a detuned Osc 2 or the chorus where a recipe uses unison).
- **Forever Pad:** warm 80s chords in the style of Alphaville's "Forever Young". Play triads or add sevenths and
  ninths, and ride the Cutoff knob across phrases for the opening swell.
- **Juno Pad:** an 80s Juno-style pad (after MusicRadar's Juno-60 walkthrough): slow swell, long release and
  thick chorus. Hold wide chords and let them overlap.
- **Analog Kick, Analog Snare and Analog Tom:** made like the TR-808's drums, and tuned to the key you play. The kick plays
  two octaves below the key (C3 plays C1): F#3 gives the classic 46 Hz. Play the snare around G3, higher for a
  tighter one, and the tom around D3, lower for a low tom and higher for a high one. All the
  drum presets play one hit at a time, like a drum machine.
- **Analog Boom Kick:** a kick with a very long boom. Play bass lines with it, on the same keys as Analog Kick.
- **Analog Shaker:** the 808's maracas. Play it around C4: higher keys sound like a smaller, brighter shaker.
- **Analog Claves:** play them at E4 for the 808's pitch.
- **Tempo-synced presets:** the echoes of SH-101 Lead, Portamento Lead, Dream Pad, Space Pad, Synth Pluck,
  Sci-Fi Sweep, Axel F Lead, Classic Lead (all three), Echo Pluck Bell, Downsweep 2, Pulsing Saws, Sync Lead,
  Late Vibrato Lead and Trance Gate, the filter sweep of Evolving Pad, the pulse width of Axel F Lead,
  the chopping of Trance Gate and the pulsing of Pulsing Saws follow the DAW's tempo.
- **80s Brass 1–6:** a family of swelling and punchy brass sounds; hold chords. The "No FX" versions are dry,
  for adding your own effects.
- **Rising Sweep:** hold a key for about five seconds: the pitch climbs an octave as the filter opens.
- **Axel F Lead and Axel F Bass:** the 80s film-theme sound. The lead's pulse-width sweep and echo follow the
  tempo; play short, detached notes. Syntorial has no recipe for the bass, so Axel F Bass is designed after the
  typical punchy analog bass of the time, for bouncy octave lines.

The **Lukas Lundh Presets** submenu has 36 presets modified by [Lukas Lundh](https://www.lukaslundh.com/)
([YouTube](https://www.youtube.com/user/roboticrealm)).

User presets are XML files in `Documents\Northlight\Presets` (`~/Documents/Northlight/Presets` on macOS and Linux),
shared by the app and the plugin. **Open Preset Folder** at the bottom of the preset menu shows the folder; presets
copied into it appear in the menu the next time it opens. Up to 1.3.0 they were kept in `%APPDATA%\Northlight\Presets`
(Windows), `~/Library/Northlight/Presets` (macOS) or `~/.config/Northlight/Presets` (Linux): the first start of a newer
version copies them to the new folder and leaves the old one as it was.
Factory presets are defined in `Source/Presets/FactoryPresets.cpp`; in a DAW they also appear as programs
(in the order of that file, so the program numbers of older presets never change).

## Files
A Visual Studio 2026 solution for Windows, and a CMake build for Linux and macOS. JUCE 9.0.6 is in `JUCE/`
(the release without its examples, docs and tools other than the CMake support).

- `Northlight.slnx`: the solution
- `Northlight.vcxproj`: static library with the synth code and JUCE (compiled once)
- `Northlight_Standalone.vcxproj`: standalone app (.exe), links Northlight
- `Northlight_VST3.vcxproj`: VST3 plugin, links Northlight
- `Northlight_Tests.vcxproj`: unit tests (console app), links Northlight
- `Northlight.props`: settings shared by all of them (plugin name, codes, version, JUCE flags)
- `CMakeLists.txt`: the CMake build. It finds the source files itself and reads the plugin name, codes,
  version, JUCE modules and JUCE flags from `Northlight.props`, so it needs no changes when those change
- `.github/workflows/build.yml`: builds, tests and checks the plugins with pluginval on Linux, macOS and Windows
  with CMake on every push, macOS only for releases, pull requests and runs started by hand (the zips are under
  Actions > the run > Artifacts); for a `vX.Y.Z` tag it attaches them to that release
- `Source/`: the synth code
  - `Parameters.h`: every parameter ID and menu choice list, shared by all the other files
  - `ParameterLayout`: defines the parameters (range, default and how values are shown)
  - `PluginProcessor`: runs the synth
  - `DSP/`: the sound. `Arpeggiator` turns the keys held into steps; `NorthlightSynthesiser` hands notes to the voices (Poly, Mono, Legato);
    `SynthVoice` is one playing note (oscillators, filter, envelopes),
    built from `Oscillator.h`, `VoiceModulation` (the LFOs, glide, vibrato and pitch envelope; uses `Lfo.h` and `LfoClock.h`), `VoiceFilter.h` (drive and the filter, made of `Svf.h` stages) and `Envelope.h`
    (Linear or `AnalogEnvelope.h` curves); with Unison it plays several copies of its oscillators and filter.
    `VoiceParameters.h` holds the parameters all voices read. `Effects/` has the effects after the synth (`Chorus`, `Delay`,
    `Reverb`) and `EffectChain`, which runs them in order and reads their parameters
  - `GUI/`: the window. `PluginEditor` creates the panels and lays them out; a `Panel` (Osc 1, Filter, ...) owns its
    controls and lays them out; `ArpeggiatorStrip` is the row above the keyboard; `PresetBar`, `Knob`, `Menu` and `Wheel` are the parts;
    `DarkLookAndFeel.h` has the colours and knob drawing
  - `Presets/`: `PresetManager` loads and saves presets; `FactoryPresets.cpp` holds the built-in ones
- `Tests/`: the unit tests (presets, saved state, arpeggiator, oscillator, LFO, envelopes, voice modes and glide, unison and voice spread, sub-oscillator, filter, key tracking, amp velocity, pitch envelope, tempo sync, chorus, delay and reverb), `RenderTool`, which plays a MIDI file through a preset into a WAV file, and `PresetTool`, which prints a preset as C++ (see Tests)
- `docs/`: pictures: `screenshot.png` for this README, `icon.png`, and `social.png`, the GitHub social preview
- `Resources/`: the standalone app's icon: `Northlight.ico`, built into the .exe by `Northlight.rc`, and `MakeIcon.ps1`,
  which draws it (run `powershell -ExecutionPolicy Bypass -File Resources\MakeIcon.ps1` after changing the drawing)

Includes are written from `Source/`, e.g. `#include "DSP/SynthVoice.h"`. Add new source files to
`Northlight.vcxproj` (ItemGroup "Project source") and to the matching filter in `Northlight.vcxproj.filters`,
or via Add > Existing Item on that project in Visual Studio. CMake picks them up by itself.

## Building
### Windows
1. Install Visual Studio 2026 with "Desktop development with C++".
2. Open `Northlight.slnx`, choose Debug/Release x64 and build.
   Set `Northlight_Standalone` as the startup project to test directly.

From the command line (Developer PowerShell for VS 2026):

    msbuild Northlight.slnx /m /p:Configuration=Release /p:Platform=x64

The CMake build below works on Windows too.

### Linux and macOS (CMake)
You need CMake 3.22 or newer and a C++17 compiler.

- **Linux:** a C++ compiler, CMake, Ninja, and the development files for ALSA, JACK, FreeType, Fontconfig,
  X11 (with its Xcomposite, Xcursor, Xext, Xinerama, Xrandr, Xrender and Xi extensions) and OpenGL.
  - Ubuntu, Debian, Linux Mint (the combination the automatic build uses):

        sudo apt install build-essential cmake ninja-build libasound2-dev libjack-jackd2-dev \
            libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev \
            libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev libgl1-mesa-dev

  - Fedora:

        sudo dnf install gcc-c++ cmake ninja-build alsa-lib-devel pipewire-jack-audio-connection-kit-devel \
            freetype-devel fontconfig-devel libX11-devel libXcomposite-devel libXcursor-devel \
            libXext-devel libXinerama-devel libXrandr-devel libXrender-devel libXi-devel mesa-libGL-devel

  - Arch, Manjaro:

        sudo pacman -S --needed base-devel cmake ninja alsa-lib jack2 freetype2 fontconfig \
            libx11 libxcomposite libxcursor libxext libxinerama libxrandr libxrender libxi mesa

    (On a PipeWire system, keep `pipewire-jack` if pacman offers to replace it: it provides JACK too.)
  - openSUSE:

        sudo zypper install gcc-c++ cmake ninja alsa-devel libjack-devel freetype2-devel fontconfig-devel \
            libX11-devel libXcomposite-devel libXcursor-devel libXext-devel libXinerama-devel \
            libXrandr-devel libXrender-devel libXi-devel Mesa-libGL-devel

  Only the Ubuntu list is tested by the automatic build. On other systems a package may be named differently:
  the first CMake or compiler error names the missing header or library.

- **macOS:** install Xcode (or its Command Line Tools: `xcode-select --install`), and CMake and Ninja
  (`brew install cmake ninja`). The build runs on Apple Silicon and Intel Macs, macOS 11 and later.

Then, in the repository folder:

    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    build/Northlight_Tests_artefacts/Release/Northlight_Tests

The plugin and app are in `build/Northlight_artefacts/Release/`:
- **Linux:** copy `VST3/Northlight.vst3` to `~/.vst3/`; run `Standalone/Northlight`.
- **macOS:** copy `VST3/Northlight.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and `AU/Northlight.component` to
  `~/Library/Audio/Plug-Ins/Components/`; `Standalone/Northlight.app` is the app.
  A build made on your own Mac runs as it is. A copy downloaded from elsewhere isn't signed by Apple, so macOS
  blocks it until you remove the download flag: `xattr -cr Northlight.vst3` (likewise for the .component and .app).

## Tests
The solution also builds `bin/<Config>/Tests/Northlight_Tests.exe`. Run it after a change: it checks every
factory preset (values in range, renders without blowing up, clipping or hanging notes), saving and loading
presets and plugin state, the oscillator, LFO, envelope curves and effects, the voice modes and glide, unison and voice spread, the filter types, drive, velocity and key tracking, amp velocity, the pitch envelope and tempo sync. "ALL TESTS PASSED" and exit code 0 means everything passed.
Pass a category to run only part of it: `Northlight_Tests.exe Presets` (or `State`, `DSP`, `Voice`).

The same program renders a MIDI file through a preset into a 48 kHz WAV file, to listen to a sound or compare it
with a recording of another synth:
`Northlight_Tests.exe --render <preset> <file.mid> <out.wav> [paramID=value ...]`. The preset is a factory preset's
name (e.g. `"Juno Pad"`), a saved Northlight preset (.xml), a `.vstpreset` from a DAW, or `init`; `paramID=value` pairs change parameters first, in
real units (e.g. `cutoff=800 filterEnvCurve=1 chorusMix=0`; IDs are in `Source/Parameters.h`).

And it turns a preset into C++, to build it into the synth: `Northlight_Tests.exe --preset-to-cpp <preset> [category]`.
Make the sound in Northlight, press Save, and give the preset's name (or its .xml file) and a category (`bass`, `pad`, ...).
It prints an entry with the values that differ from the defaults, to paste at the end of the list in
`Source/Presets/FactoryPresets.cpp`.

## Output
- `bin/<Config>/Standalone/Northlight.exe`
- `bin/<Config>/VST3/Northlight.vst3/`: copy the whole folder to `C:\Program Files\Common Files\VST3\`

Release builds link the C++ runtime in (`/MT`, set in `Northlight.props`), so they run on any 64-bit
Windows PC without the Visual C++ Redistributable. Debug builds still use the runtime DLLs.

## Version history

**1.5.0**
- Arpeggiator, in a strip above the keyboard: Up, Down, Up+Down or Random over 1 to 3 octaves, on the song's beat or at
  its own speed, with Hold and Gate.
- Drift, in the Unison panel: every oscillator wanders slowly in pitch, up to 10 cents, like an old analog synth.
- Noise, in the Sub + Noise panel: noise next to both oscillators, for breath, attacks and drums.
- 13 new presets: Juno Arp, Night Drive Arp, Acid Arp, Falling Stars, Worn Poly, Faded Tape Pad, Two Saw Lead, Supersaw Bass,
  Reed E-Piano, Wah Clav, Analog Boom Kick, Analog Shaker and Analog Claves. The arpeggiator presets have their own submenu, Arp.
- 27 presets have a new sound: Acid, Funky, Picked, Plucky, Resonant, Rubber, SH-101, Sub and Synth Pop Bass; Airy, Choir, Juno,
  Soft, Space, Sweep and Warm Pad; Brass Stab and Synth Brass; Clav, E-Piano, FM E-Piano and Organ; Flute and Gimme Lead;
  Analog Kick, Snare and Tom, which are now close to the TR-808's.
- The factory presets are about equally loud. Projects keep the sound and level they were saved with.
- Removed 8 presets: Breathy Flute, Deep Sub Bass, Percussive Synth, Tremolo Organ, Tremolo Strings, True Pad, Vibrato Keys and
  Wobble Bass. Projects that use them keep their sound, but in a DAW the program numbers of most other presets are up to 8 lower.
- Fixed: Drive could shift the signal off centre with a narrow pulse or FM, which took headroom. Such sounds may differ slightly.

**1.4.0**
- Osc 2: hard sync (the Sync switch), ring modulation (Ring) and FM, for sync leads, bells, electric pianos and growls.
- LFO 2, with the same controls as LFO 1. Both get Free (the LFO runs on by itself instead of restarting with each note,
  and with Sync on it follows the song's beat) and Fade In (for vibrato that comes in late).
- LFO: new targets Osc 2 Pitch, FM and Pan, and the new shape Smooth Rnd. Automation of the Target and Shape menus may
  need checking in older projects, since the menus got longer.
- Pitch Envelope: a Target (both oscillators, only Osc 2 for sync sweeps, or FM) and an Attack.
- 11 new presets: Sync Lead, Sync Bass, Ring Bells, FM E-Piano, FM Growl Bass, Metal Gong, Late Vibrato Lead,
  Auto-Pan E-Piano, Drifting Pad, Sync Sweep Pad and Trance Gate. In a DAW they come after the older presets, so every
  program number stays the same.
- Jump Brass has a new sound: a brassier attack, and chords that keep their level while held. Projects that use it keep
  the old sound.
- New layout: the LFOs side by side, Pitch Envelope next to Filter Envelope, and Voice first in the bottom row.

**1.3.1**
- 32 presets modified by [Lukas Lundh](https://www.lukaslundh.com/), in a new submenu of the preset menu: Lukas Lundh Presets.
  In a DAW they come after the older presets, so every program number stays the same.
- Resonance works as on most synths: 0-100 %, where 0 % is a flat filter without a peak. The knob used to go lower,
  to a duller filter: sounds saved with Resonance below 0.71 now load at 0 % and get a little brighter. Automation
  of Resonance follows the new scale, so check it in older projects.
- LFO: new shape Saw Down, which hits at once and then falls, for rhythms. The old, rising Saw is now called Saw Up.
  Automation of the Shape menu itself may need checking, since the menu got longer.
- User presets are kept in `Documents\Northlight\Presets`. The ones you have are copied there the first time you start
  1.3.1. Open Preset Folder, in the preset menu, shows the folder.
- The Unison Phase choice Sync is now called Same, so it isn't mistaken for oscillator sync.
- Install tip for older DAWs (such as Cubase 8) that don't find the plugin.

**1.3.0**
- Analog envelope curves: a Curve menu in the Amp and Filter Envelope panels (Linear or Analog). Analog is shaped
  like an analog synth's envelope, for snappier plucks and basses.
- Filter Key Track: the cutoff can follow the note played, so high notes don't get darker.
- Unison panel: up to 8 copies of the oscillators per note, with Detune, Width and Phase, for supersaws,
  wide pads and thick basses.
- Voice Spread: small fixed differences between voices in pitch, cutoff and envelope times, like an analog polysynth.
- Sub-oscillator (Sub panel): a square or sine one or two octaves below Osc 1, with its own Mix.
- Chorus modes I, II and I+II, modelled on the Juno-60's chorus, next to the Classic chorus.
- The window can be resized (60 to 160 %), and the panels are arranged in four rows in the order the sound flows:
  sources, filter, envelopes and voice, effects. Env Amount moved to the Filter Envelope panel (as Amount), Bend and
  Vib Rate to the Voice panel, and the oscillators' Width knobs are now called PW.
- The factory presets were improved: many use the new features (analog curves, Key Track, unison, the sub-oscillator,
  the Juno chorus), each matched in level to its old sound. Africa Brass and Brass Stab were reworked.
- 10 new presets: Synthwave Bass, Fat Line Bass, Supersaw Chords, 80s Strings, Stacked Brass, Rave Hoover,
  Deep Sub Bass, Vibrato Keys, Future Pluck and Vintage Poly. In a DAW they come after the older presets,
  so every program number stays the same.
- Projects and user presets saved with earlier versions load with the same settings and sound, since the new
  controls default to off. Only a factory preset loaded again from the menu gets its new sound.

**1.2.0**
- Pitch Envelope panel (Amount, Decay): notes can start above or below their pitch and slide to it.
- 16 voices instead of 8, and a note that has to give up its voice (all busy) fades out instead of clicking.
- Tempo sync: a Sync menu in the LFO and Delay panels locks the LFO speed or the echo time to a note length
  at the DAW's tempo.
- Filter Slope: 12 or 24 dB per octave.
- Presets sorted into categories (Bass, Lead, Brass, Pad, Keys, Pluck, Drums, FX), one submenu each in the preset menu.
- 63 new presets in every category (see Presets), among them songs from Syntorial's recipes, analog drums and
  classic analog basses, leads, pads and strings.
- Removed the Shaker preset.
- In a DAW, the new presets come after the older ones. With Shaker gone, the presets that came after it
  (Wind Sweep to Vocal Lead) are one program number lower.
- macOS (VST3, AU, Standalone) and Linux (VST3, Standalone) versions, added to the release afterwards
  (same code, built with the new CMake build).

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

## Contributing
Bug reports and pull requests are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md).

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
