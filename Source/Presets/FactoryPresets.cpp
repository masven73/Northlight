#include "Presets/FactoryPresets.h"
#include "Parameters.h"

// Times in seconds, sustain and mix 0..1, filter env amount in octaves, gain in dB.
// Menus use the names from Parameters.h (Waveform::saw, LfoTarget::cutoff, ...).
// Each preset's category (Cat::bass, ...) picks its submenu in the preset menu.
const std::vector<FactoryPreset>& getFactoryPresets()
{
    using namespace ParamID;
    namespace Cat = PresetCategory;

    // Menu choices (Waveform::saw, ...) are stored as floats like every other value: that is intended
   #pragma warning (push)
   #pragma warning (disable: 4244)
    static const std::vector<FactoryPreset> presets
    {
        { "Init", Cat::init, {} },

        // Second saw slightly detuned: thicker pluck. Velocity on the filter: play harder for more snap.
        { "Plucky Bass", Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 6.0f }, { osc2Mix, 0.35f },
                                       { attack, 0.002f }, { decay, 0.4f }, { sustain, 0.6f }, { release, 0.08f },
                                       { cutoff, 250.0f }, { resonance, 1.8f }, { filterEnvAmount, 4.0f },
                                       { filterAttack, 0.001f }, { filterDecay, 0.18f }, { filterSustain, 0.0f }, { filterRelease, 0.1f },
                                       { filterVelocity, 0.5f },
                                       { gain, -14.0f } } },

        // Deliberately one saw, like the classic acid bass line synth. Legato with a short glide:
        // overlapping notes slide without a new filter sweep, separate notes pluck.
        // Some drive for the squelch, and velocity on the filter as an accent: hard notes bite.
        { "Acid Bass",   Cat::bass,  { { wave, Waveform::saw },
                                       { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.7f }, { release, 0.06f },
                                       { cutoff, 180.0f }, { resonance, 3.8f }, { filterEnvAmount, 4.5f },
                                       { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f }, { filterRelease, 0.1f },
                                       { filterDrive, 0.35f }, { filterVelocity, 0.4f },
                                       { voiceMode, VoiceMode::legato }, { glide, 0.06f },
                                       { gain, -18.0f } } },   // high resonance peaks loud

        // Sine + a quiet triangle an octave up, so the bass is audible on small speakers too
        { "Sub Bass",    Cat::bass,  { { wave, Waveform::sine }, { osc2Wave, Waveform::triangle }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                       { attack, 0.005f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.15f },
                                       { cutoff, 2000.0f }, { resonance, 0.707f } } },

        // Two detuned saws, and a very slow LFO that keeps the filter gently moving. Slow, deep chorus for width. A large, soft reverb.
        { "Soft Pad",    Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                                       { attack, 0.8f }, { decay, 1.0f }, { sustain, 0.8f }, { release, 1.5f },
                                       { cutoff, 600.0f }, { resonance, 0.9f }, { filterEnvAmount, 2.0f },
                                       { filterAttack, 1.5f }, { filterDecay, 2.0f }, { filterSustain, 0.5f }, { filterRelease, 1.5f },
                                       { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.25f }, { lfoDepth, 0.15f },
                                       { chorusRate, 0.4f }, { chorusDepth, 0.7f }, { chorusMix, 0.5f },
                                       { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.43f },
                                       { vibRate, 4.5f }, { gain, -15.0f } } },

        // Square with a quiet saw an octave up for extra bite; a dotted-eighth ping-pong echo (375 ms = 120 BPM).
        // Mono with a quick glide between every note, like a classic monosynth lead. A little drive for grit.
        { "Bright Lead", Cat::lead,  { { wave, Waveform::square }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 3.0f }, { osc2Mix, 0.25f },
                                       { attack, 0.005f }, { decay, 0.2f }, { sustain, 0.9f }, { release, 0.2f },
                                       { cutoff, 2500.0f }, { resonance, 1.2f }, { filterEnvAmount, 1.5f },
                                       { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.4f }, { filterRelease, 0.2f },
                                       { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.35f }, { delayTone, 4000.0f }, { delayMix, 0.25f },
                                       { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                       { filterDrive, 0.25f },
                                       { voiceMode, VoiceMode::mono }, { glide, 0.04f },
                                       { vibRate, 5.5f }, { gain, -14.0f } } },

        // Filter sweeps down; a square an octave below keeps body as it closes
        { "Downsweep",   Cat::fx,    { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                       { attack, 0.005f }, { decay, 1.5f }, { sustain, 0.5f }, { release, 0.4f },
                                       { cutoff, 4000.0f }, { resonance, 2.5f }, { filterEnvAmount, -3.0f },
                                       { filterAttack, 0.001f }, { filterDecay, 1.5f }, { filterSustain, 0.0f }, { filterRelease, 0.4f } } },

        // Triangle on its own: soft and hollow. Push the mod wheel up for vibrato. Played in a small hall.
        // Legato, like a real flute: overlapping notes are slurred (no new attack).
        // (Breathy Flute further down is the two-oscillator version.)
        { "Flute",       Cat::lead,  { { wave, Waveform::triangle },
                                       { attack, 0.08f }, { decay, 0.3f }, { sustain, 0.85f }, { release, 0.25f },
                                       { cutoff, 3000.0f }, { resonance, 0.707f }, { vibRate, 5.0f },
                                       { reverbSize, 0.6f }, { reverbDamping, 0.6f }, { reverbMix, 0.28f },
                                       { voiceMode, VoiceMode::legato } } },

        // Narrow pulse: thin, nasal, 8-bit style. A slow LFO nudges the width for a little movement.
        // A short bright ping-pong echo, like the echo trick of old game music. Mono without glide:
        // one note per channel, as on the old sound chips.
        { "Chip Lead",   Cat::lead,  { { wave, Waveform::pulse }, { pulseWidth, 0.125f },
                                       { attack, 0.002f }, { decay, 0.1f }, { sustain, 0.8f }, { release, 0.05f },
                                       { cutoff, 12000.0f }, { resonance, 0.707f },
                                       { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 0.4f }, { lfoDepth, 0.2f },
                                       { delayMode, DelayMode::pingPong }, { delayTime, 150.0f }, { delayFeedback, 0.4f }, { delayTone, 8000.0f }, { delayMix, 0.25f },
                                       { voiceMode, VoiceMode::mono },
                                       { gain, -18.0f } } },

        // Noise: short burst, no pitch
        { "Shaker",      Cat::drums, { { wave, Waveform::noise },
                                       { attack, 0.001f }, { decay, 0.09f }, { sustain, 0.0f }, { release, 0.07f },
                                       { cutoff, 7000.0f }, { resonance, 0.8f } } },

        // Noise through a slowly opening resonant filter; a slow LFO adds gusts; a big, dark reverb makes it a wide open space
        { "Wind Sweep",  Cat::fx,    { { wave, Waveform::noise },
                                       { attack, 1.5f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 2.0f },
                                       { cutoff, 500.0f }, { resonance, 3.5f }, { filterEnvAmount, 2.5f },
                                       { filterAttack, 3.0f }, { filterDecay, 3.0f }, { filterSustain, 0.2f }, { filterRelease, 2.0f },
                                       { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.2f }, { lfoDepth, 0.3f },
                                       { reverbSize, 0.9f }, { reverbDamping, 0.7f }, { reverbMix, 0.5f },
                                       { gain, -12.0f } } },   // the reverb adds to the noise peaks

        // ---- Two oscillators ----

        // Two saws a few cents apart: they drift in and out of phase, which sounds wide.
        // A light chorus spreads them across the stereo field without blurring the lead.
        // An eighth-note ping-pong echo (250 ms = 120 BPM) and some room behind it.
        // Legato: overlapping notes glide into each other.
        { "Supersaw Lead",  Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 12.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.005f }, { decay, 0.3f }, { sustain, 0.85f }, { release, 0.3f },
                                          { cutoff, 6000.0f }, { resonance, 0.9f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.5f }, { filterSustain, 0.5f }, { filterRelease, 0.3f },
                                          { chorusRate, 0.8f }, { chorusDepth, 0.35f }, { chorusMix, 0.35f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 250.0f }, { delayFeedback, 0.3f }, { delayTone, 5000.0f }, { delayMix, 0.2f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.4f }, { reverbMix, 0.22f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.1f },
                                          { vibRate, 5.5f }, { gain, -15.0f } } },

        // Square an octave below the saw adds weight underneath. Mono: a bass line never muddies into chords.
        // Velocity on the filter: soft notes round, hard notes punchy.
        { "Fat Bass",       Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.45f },
                                          { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.8f }, { release, 0.08f },
                                          { cutoff, 300.0f }, { resonance, 1.5f }, { filterEnvAmount, 3.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.1f }, { filterRelease, 0.1f },
                                          { filterVelocity, 0.4f },
                                          { voiceMode, VoiceMode::mono } } },

        // Osc 2 a fifth up (7 semitones): every key plays a power chord. Slow LFO breathes the filter,
        // a gentle chorus widens it. Long, bright reverb.
        { "Fifths Pad",     Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Semi, 7.0f }, { osc2Detune, 4.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.6f }, { decay, 1.0f }, { sustain, 0.8f }, { release, 1.5f },
                                          { cutoff, 700.0f }, { resonance, 0.9f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 1.2f }, { filterDecay, 2.0f }, { filterSustain, 0.5f }, { filterRelease, 1.5f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.15f }, { lfoDepth, 0.2f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.5f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.85f }, { reverbDamping, 0.4f }, { reverbMix, 0.47f },
                                          { gain, -15.0f } } },

        // A little noise under a triangle sounds like breath; a slightly bigger room than Flute.
        // Legato with a touch of glide: slurred notes bend into each other, like a flute played expressively.
        { "Breathy Flute",  Cat::lead,  { { wave, Waveform::triangle }, { osc2Wave, Waveform::noise }, { osc2Mix, 0.05f },
                                          { attack, 0.08f }, { decay, 0.3f }, { sustain, 0.85f }, { release, 0.25f },
                                          { cutoff, 3500.0f }, { resonance, 0.707f }, { vibRate, 5.0f },
                                          { reverbSize, 0.7f }, { reverbDamping, 0.6f }, { reverbMix, 0.37f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.04f } } },

        // Sine plus a square an octave up, no filter movement: simple organ
        // (Tremolo Organ further down adds an LFO on volume)
        { "Organ",          Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.005f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.08f },
                                          { cutoff, 4000.0f }, { resonance, 0.707f }, { gain, -14.0f } } },

        // Narrow pulse (thin, reedy) + wider detuned pulse (fuller): the two drift
        // against each other. Fixed widths on purpose: PWM Strings is the LFO-swept version.
        // Chorus at about half mix: the classic 80s polysynth pad. Medium reverb.
        { "Pulse Pad",      Cat::pad,   { { wave, Waveform::pulse }, { pulseWidth, 0.15f },
                                          { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.4f }, { osc2Detune, 9.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.3f }, { decay, 0.8f }, { sustain, 0.8f }, { release, 1.0f },
                                          { cutoff, 1500.0f }, { resonance, 1.0f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.6f }, { filterDecay, 1.5f }, { filterSustain, 0.4f }, { filterRelease, 1.0f },
                                          { chorusRate, 0.6f }, { chorusDepth, 0.6f }, { chorusMix, 0.5f },
                                          { reverbSize, 0.75f }, { reverbDamping, 0.5f }, { reverbMix, 0.34f },
                                          { vibRate, 4.5f }, { gain, -16.0f } } },

        // ---- LFO ----

        // LFO opens and closes a resonant filter: the classic wobble. Legato: overlapping notes glide
        // and the wobble keeps going, separate notes restart it. Drive makes the wobble growl.
        { "Wobble Bass",    Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.002f }, { decay, 0.3f }, { sustain, 1.0f }, { release, 0.1f },
                                          { cutoff, 220.0f }, { resonance, 2.5f }, { filterDrive, 0.4f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 3.0f }, { lfoDepth, 0.8f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.08f },
                                          { gain, -14.0f } } },

        // LFO on volume: organ with a rotary-speaker-like tremolo
        { "Tremolo Organ",  Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.005f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.08f },
                                          { cutoff, 4000.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::volume }, { lfoRate, 6.0f }, { lfoDepth, 0.5f },
                                          { gain, -14.0f } } },

        // LFO sweeps both pulse widths slowly: the classic PWM string pad. The chorus runs at a
        // different speed from the LFO, so the two movements don't line up. Reverb like a string section in a hall.
        { "PWM Strings",    Cat::pad,   { { wave, Waveform::pulse }, { pulseWidth, 0.5f },
                                          { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.5f }, { osc2Detune, 6.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.5f }, { decay, 1.0f }, { sustain, 0.85f }, { release, 1.2f },
                                          { cutoff, 2500.0f }, { resonance, 0.8f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 0.6f }, { lfoDepth, 0.8f },
                                          { chorusRate, 0.45f }, { chorusDepth, 0.5f }, { chorusMix, 0.45f },
                                          { reverbSize, 0.7f }, { reverbDamping, 0.5f }, { reverbMix, 0.31f },
                                          { gain, -14.0f } } },

        // Random LFO on a resonant filter: a new filter step every cycle (sample & hold).
        // A dark eighth-note ping-pong echo (250 ms) scatters the bleeps across the stereo field.
        { "Random Bleeps",  Cat::fx,    { { wave, Waveform::saw },
                                          { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.2f },
                                          { cutoff, 900.0f }, { resonance, 3.0f },
                                          { lfoShape, LfoShape::random }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 8.0f }, { lfoDepth, 0.6f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 250.0f }, { delayFeedback, 0.45f }, { delayTone, 3000.0f }, { delayMix, 0.3f },
                                          { gain, -20.0f } } },   // the random filter steps vary the peak from run to run: keep headroom

        // Added after 1.0.0 (new presets go at the end, so the DAW's program numbers stay the same)

        // High-pass filter: two saws an octave apart with all the low end taken out, so it floats above
        // a bass line. A very slow LFO breathes the cutoff; chorus and a big soft reverb add the air.
        { "Airy Pad",       Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 6.0f }, { osc2Mix, 0.4f },
                                          { attack, 1.2f }, { decay, 1.0f }, { sustain, 0.9f }, { release, 2.0f },
                                          { filterType, FilterType::highPass }, { cutoff, 600.0f }, { resonance, 1.2f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.12f }, { lfoDepth, 0.25f },
                                          { chorusRate, 0.3f }, { chorusDepth, 0.6f }, { chorusMix, 0.5f },
                                          { reverbSize, 0.85f }, { reverbDamping, 0.3f }, { reverbMix, 0.5f },
                                          { gain, -12.0f } } },

        // Band-pass filter with high resonance: a vowel-like peak, and a slow LFO moves it like a mouth
        // opening and closing. Driven a little, velocity opens the filter, legato with a short glide.
        { "Vocal Lead",     Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Detune, 5.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.02f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.25f },
                                          { filterType, FilterType::bandPass }, { cutoff, 900.0f }, { resonance, 3.0f },
                                          { filterDrive, 0.3f }, { filterVelocity, 0.3f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.5f }, { lfoDepth, 0.25f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.3f }, { delayTone, 4000.0f }, { delayMix, 0.2f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.07f },
                                          { vibRate, 5.5f }, { gain, -16.0f } } },   // the resonant band-pass peak is loud

        // Added after 1.1.0

        // ---- Bass ----

        // Two saws a quarter tone apart beat slowly against each other: the dark, moving drum & bass "Reese".
        // A very slow LFO on the filter adds to the movement. Mono with a short glide.
        { "Reese Bass",     Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 25.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.005f }, { decay, 0.5f }, { sustain, 1.0f }, { release, 0.12f },
                                          { cutoff, 500.0f }, { resonance, 1.0f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.5f }, { filterSustain, 0.3f }, { filterRelease, 0.12f },
                                          { filterDrive, 0.2f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.3f }, { lfoDepth, 0.15f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.05f },
                                          { gain, -12.0f } } },

        // Square with a sine an octave below, and a resonant filter that snaps shut: a bouncy, rubbery bass.
        // Legato with a longer glide, so overlapping notes slide like a fretless bass.
        { "Rubber Bass",    Cat::bass,  { { wave, Waveform::square }, { osc2Wave, Waveform::sine }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.002f }, { decay, 0.35f }, { sustain, 0.5f }, { release, 0.08f },
                                          { cutoff, 200.0f }, { resonance, 2.8f }, { filterEnvAmount, 3.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.15f }, { filterSustain, 0.0f }, { filterRelease, 0.08f },
                                          { filterVelocity, 0.3f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.12f },
                                          { gain, -16.0f } } },

        // A saw that fades out like a plucked string, with a sine an octave below for body: an electric bass.
        // Velocity sets how bright each note is, like picking harder.
        { "Picked Bass",    Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::sine }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.002f }, { decay, 1.2f }, { sustain, 0.3f }, { release, 0.1f },
                                          { cutoff, 400.0f }, { resonance, 0.9f }, { filterEnvAmount, 2.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.2f }, { filterRelease, 0.1f },
                                          { filterVelocity, 0.5f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -10.0f } } },

        // ---- Lead ----

        // Heavy drive into a very resonant filter: a screaming, distorted lead. Mono with glide,
        // and a little echo behind it.
        { "Screamer Lead",  Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Detune, 8.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.005f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.2f },
                                          { cutoff, 1800.0f }, { resonance, 3.2f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.5f }, { filterRelease, 0.2f },
                                          { filterDrive, 0.8f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.3f }, { delayTone, 4000.0f }, { delayMix, 0.15f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.06f },
                                          { vibRate, 6.0f }, { gain, -18.0f } } },

        // A pure sine with a gentle vibrato from the LFO (about a quarter of a semitone): a whistled melody.
        // Legato with a little glide, in a room.
        { "Whistle",        Cat::lead,  { { wave, Waveform::sine },
                                          { attack, 0.03f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.15f },
                                          { cutoff, 8000.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 5.5f }, { lfoDepth, 0.02f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.25f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.05f } } },

        // The filter opens a little after each note starts, like a brass player's breath. Play harder for
        // a brighter, more biting note. A touch of chorus and room.
        { "Synth Brass",    Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 7.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.05f }, { decay, 0.4f }, { sustain, 0.8f }, { release, 0.25f },
                                          { cutoff, 500.0f }, { resonance, 1.0f }, { filterEnvAmount, 2.5f },
                                          { filterAttack, 0.08f }, { filterDecay, 0.5f }, { filterSustain, 0.5f }, { filterRelease, 0.25f },
                                          { filterVelocity, 0.5f },
                                          { chorusRate, 0.6f }, { chorusDepth, 0.4f }, { chorusMix, 0.25f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { gain, -15.0f } } },

        // The bouncy staccato square lead of the early-70s instrumental "Popcorn" (after Syntorial's recipe):
        // one square, Mono, a very short envelope that pops and dies away, no effects. Play it in the upper
        // octaves, short and detached. (The recipe uses filter key tracking, which Northlight doesn't have yet,
        // so the cutoff is set for the octaves around C5; a tiny filter blip adds the pop.)
        { "Popcorn Lead",   Cat::lead,  { { wave, Waveform::square },
                                          { attack, 0.003f }, { decay, 0.15f }, { sustain, 0.0f }, { release, 0.06f },
                                          { cutoff, 2500.0f }, { resonance, 0.9f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.08f }, { filterSustain, 0.0f }, { filterRelease, 0.06f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -12.0f } } },

        // ---- Pad ----

        // Saw over a triangle an octave down, filtered low and drowned in a large, dark reverb.
        { "Dark Pad",       Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::triangle }, { osc2Octave, -1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.4f },
                                          { attack, 1.5f }, { decay, 2.0f }, { sustain, 0.9f }, { release, 2.5f },
                                          { cutoff, 350.0f }, { resonance, 0.8f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.1f }, { lfoDepth, 0.1f },
                                          { chorusRate, 0.3f }, { chorusDepth, 0.6f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.8f }, { reverbMix, 0.5f },
                                          { gain, -10.0f } } },

        // Band-pass filter on two detuned saws: an "aah"-like vowel. Deep chorus makes it a choir,
        // and a slow LFO moves the vowel a little.
        { "Choir Pad",      Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 10.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.9f }, { decay, 1.0f }, { sustain, 0.9f }, { release, 1.8f },
                                          { filterType, FilterType::bandPass }, { cutoff, 1000.0f }, { resonance, 1.5f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.3f }, { lfoDepth, 0.1f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.7f }, { chorusMix, 0.5f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.45f },
                                          { vibRate, 5.0f }, { gain, -10.0f } } },

        // A slow filter envelope: every chord starts dark and opens over several seconds. Hold the keys.
        { "Sweep Pad",      Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.3f }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.5f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 2.0f },
                                          { cutoff, 200.0f }, { resonance, 2.0f }, { filterEnvAmount, 4.0f },
                                          { filterAttack, 4.0f }, { filterDecay, 4.0f }, { filterSustain, 0.3f }, { filterRelease, 2.0f },
                                          { chorusRate, 0.4f }, { chorusDepth, 0.6f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.4f },
                                          { gain, -16.0f } } },

        // ---- Keys ----

        // Sine with a quiet triangle an octave up, fading like a struck tine. A gentle tremolo from the LFO
        // and some chorus give the classic electric piano wobble. Harder notes are brighter.
        { "E-Piano",        Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::triangle }, { osc2Octave, 1.0f }, { osc2Detune, 2.0f }, { osc2Mix, 0.25f },
                                          { attack, 0.002f }, { decay, 1.8f }, { sustain, 0.25f }, { release, 0.4f },
                                          { cutoff, 3000.0f }, { resonance, 0.7f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.6f }, { filterSustain, 0.0f }, { filterRelease, 0.4f },
                                          { filterVelocity, 0.4f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::volume }, { lfoRate, 4.5f }, { lfoDepth, 0.2f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.4f }, { chorusMix, 0.3f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { gain, -12.0f } } },

        // Narrow pulse through a resonant filter that snaps shut: the funky, percussive clavinet.
        // Velocity on the filter: play harder for more snap.
        { "Clav",           Cat::keys,  { { wave, Waveform::pulse }, { pulseWidth, 0.15f },
                                          { attack, 0.001f }, { decay, 0.5f }, { sustain, 0.3f }, { release, 0.05f },
                                          { cutoff, 1200.0f }, { resonance, 2.0f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.2f }, { filterSustain, 0.1f }, { filterRelease, 0.05f },
                                          { filterVelocity, 0.6f },
                                          { gain, -22.0f } } },

        // Two sines an octave and a fifth apart that ring on after the key is released: bells.
        // A long, bright reverb.
        { "Bells",          Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 1.0f }, { osc2Semi, 7.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.001f }, { decay, 3.0f }, { sustain, 0.0f }, { release, 2.5f },
                                          { cutoff, 6000.0f }, { resonance, 0.707f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.3f }, { reverbMix, 0.35f },
                                          { gain, -14.0f } } },

        // Triangle with a sine two octaves up, short and tinkling: a music box. Soft notes stay fairly loud
        // (Amp Velocity 50 %), as on the real thing.
        { "Music Box",      Cat::keys,  { { wave, Waveform::triangle }, { osc2Wave, Waveform::sine }, { osc2Octave, 2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.9f }, { sustain, 0.0f }, { release, 0.9f },
                                          { cutoff, 8000.0f }, { resonance, 0.707f }, { ampVelocity, 0.5f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.4f }, { reverbMix, 0.3f },
                                          { gain, -12.0f } } },

        // ---- Pluck ----

        // Two detuned saws and a filter that closes fast: the bright pluck of pop and trance chords.
        { "Bright Pluck",   Cat::pluck, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 9.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.001f }, { decay, 0.35f }, { sustain, 0.0f }, { release, 0.3f },
                                          { cutoff, 600.0f }, { resonance, 1.3f }, { filterEnvAmount, 3.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.2f }, { filterSustain, 0.0f }, { filterRelease, 0.3f },
                                          { filterVelocity, 0.4f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -15.0f } } },

        // Triangle with a quiet sine an octave up that rings for a long time, in a large hall: a harp.
        { "Harp",           Cat::pluck, { { wave, Waveform::triangle }, { osc2Wave, Waveform::sine }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                          { attack, 0.001f }, { decay, 2.5f }, { sustain, 0.0f }, { release, 1.2f },
                                          { cutoff, 2500.0f }, { resonance, 0.707f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.0f }, { filterRelease, 1.2f },
                                          { reverbSize, 0.75f }, { reverbDamping, 0.5f }, { reverbMix, 0.35f },
                                          { gain, -12.0f } } },

        // A sine with a quiet one two octaves up (the overtone of a marimba bar), short and woody.
        { "Marimba",        Cat::pluck, { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                          { attack, 0.001f }, { decay, 0.5f }, { sustain, 0.0f }, { release, 0.4f },
                                          { cutoff, 5000.0f }, { resonance, 0.707f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.18f },
                                          { gain, -13.0f } } },

        // A short pluck into a long ping-pong echo (dotted eighths at 120 BPM): play a few notes and let
        // the echoes make the pattern.
        { "Echo Pluck",     Cat::pluck, { { wave, Waveform::square }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 4.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.25f }, { sustain, 0.0f }, { release, 0.2f },
                                          { cutoff, 900.0f }, { resonance, 1.5f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.15f }, { filterSustain, 0.0f }, { filterRelease, 0.2f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.55f }, { delayTone, 3500.0f }, { delayMix, 0.35f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -16.0f } } },

        // ---- Drums ----

        // A sine that starts two octaves up and drops to the note in 60 ms (the pitch envelope), then booms
        // for most of a second: the classic analog drum machine kick. It's tuned to the key played: around C1-C2 for a deep
        // kick, higher for a punchier one. A little drive warms it up; velocity sets the level.
        // Mono, like the one kick voice of a drum machine: each hit cuts off the one before.
        { "Analog Kick",    Cat::drums, { { wave, Waveform::sine },
                                          { attack, 0.001f }, { decay, 0.8f }, { sustain, 0.0f }, { release, 0.8f },
                                          { pitchEnvAmount, 24.0f }, { pitchEnvDecay, 0.06f },
                                          { filterDrive, 0.25f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -6.0f } } },

        // A shorter, higher drop (a fifth) on a sine with a little triangle on top: a tuned analog tom.
        // Play it across the keyboard for low, mid and high toms.
        { "Analog Tom",     Cat::drums, { { wave, Waveform::sine }, { osc2Wave, Waveform::triangle }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.15f },
                                          { attack, 0.001f }, { decay, 0.45f }, { sustain, 0.0f }, { release, 0.45f },
                                          { pitchEnvAmount, 7.0f }, { pitchEnvDecay, 0.15f },
                                          { reverbSize, 0.4f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { gain, -12.0f } } },

        // ---- FX ----

        // A fast saw LFO sweeps the pitch up two octaves, again and again: laser shots. Each note fades
        // quickly, and the echo sends the shots bouncing left and right.
        { "Laser Zap",      Cat::fx,    { { wave, Waveform::saw },
                                          { attack, 0.001f }, { decay, 0.4f }, { sustain, 0.0f }, { release, 0.2f },
                                          { cutoff, 3000.0f }, { resonance, 2.5f },
                                          { lfoShape, LfoShape::saw }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 6.0f }, { lfoDepth, 1.0f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 250.0f }, { delayFeedback, 0.4f }, { delayTone, 5000.0f }, { delayMix, 0.25f },
                                          { gain, -19.0f } } },

        // A slow triangle LFO swings the pitch up and down by about a fifth: a siren.
        { "Siren",          Cat::fx,    { { wave, Waveform::triangle },
                                          { attack, 0.2f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.5f },
                                          { cutoff, 3000.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 0.5f }, { lfoDepth, 0.6f },
                                          { reverbSize, 0.7f }, { reverbDamping, 0.5f }, { reverbMix, 0.3f },
                                          { gain, -16.0f } } },

        // Filtered noise that swells and fades every eight seconds or so (LFO on volume): waves on a beach.
        // Hold a chord and listen.
        { "Ocean Waves",    Cat::fx,    { { wave, Waveform::noise },
                                          { attack, 2.0f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 3.0f },
                                          { cutoff, 1200.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::volume }, { lfoRate, 0.12f }, { lfoDepth, 0.9f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.6f }, { reverbMix, 0.5f },
                                          { gain, -6.0f } } },
    };
   #pragma warning (pop)

    return presets;
}
