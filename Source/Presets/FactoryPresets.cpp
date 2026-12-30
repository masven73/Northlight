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
   #if JUCE_MSVC
    #pragma warning (push)
    #pragma warning (disable: 4244)
   #endif
    static const std::vector<FactoryPreset> presets
    {
        { "Init", Cat::init, {} },

        // Second saw slightly detuned: thicker pluck. Velocity on the filter: play harder for more snap.
        { "Plucky Bass", Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 6.0f }, { osc2Mix, 0.35f },
                                       { attack, 0.002f }, { decay, 0.4f }, { sustain, 0.6f }, { release, 0.08f },
                                       { cutoff, 250.0f }, { resonance, 1.8f }, { filterEnvAmount, 4.0f },
                                       { filterAttack, 0.001f }, { filterDecay, 0.36f }, { filterSustain, 0.0f }, { filterRelease, 0.2f },
                                       { filterVelocity, 0.5f },
                                       { filterEnvCurve, EnvCurve::analog }, { gain, -14.0f } } },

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

        // Sine + a quiet triangle an octave up, so the bass is audible on small speakers too. Mono, so low notes
        // don't pile up; a little drive behind a low cutoff adds soft harmonics around the round sine core.
        { "Sub Bass",    Cat::bass,  { { wave, Waveform::sine }, { osc2Wave, Waveform::triangle }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                       { voiceMode, VoiceMode::mono },
                                       { ampEnvCurve, EnvCurve::analog }, { attack, 0.005f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.12f },
                                       { cutoff, 900.0f }, { resonance, 0.707f }, { filterDrive, 0.25f },
                                       { gain, -15.0f } } },

        // Two detuned saws, and a very slow LFO that keeps the filter gently moving. Slow, deep chorus for width. A large, soft reverb.
        { "Soft Pad",    Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                                       { attack, 0.8f }, { decay, 1.0f }, { sustain, 0.8f }, { release, 1.5f },
                                       { cutoff, 600.0f }, { resonance, 0.9f }, { filterEnvAmount, 2.0f },
                                       { filterAttack, 1.5f }, { filterDecay, 2.0f }, { filterSustain, 0.5f }, { filterRelease, 1.5f },
                                       { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.25f }, { lfoDepth, 0.15f },
                                       { chorusRate, 0.4f }, { chorusDepth, 0.7f }, { chorusMix, 0.5f },
                                       { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.43f },
                                       { voiceSpread, 0.3f },
                                       { vibRate, 4.5f }, { gain, -14.0f } } },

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

        // Noise through a slowly opening resonant filter; a slow LFO adds gusts; a big, dark reverb makes it a wide open space
        { "Wind Sweep",  Cat::fx,    { { wave, Waveform::noise },
                                       { attack, 1.5f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 2.0f },
                                       { cutoff, 500.0f }, { resonance, 3.5f }, { filterEnvAmount, 2.5f },
                                       { filterAttack, 3.0f }, { filterDecay, 3.0f }, { filterSustain, 0.2f }, { filterRelease, 2.0f },
                                       { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.2f }, { lfoDepth, 0.3f },
                                       { reverbSize, 0.9f }, { reverbDamping, 0.7f }, { reverbMix, 0.5f },
                                       { gain, -17.0f } } },   // the reverb adds to the noise peaks, which vary from run to run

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
                                          { unisonVoices, 7.0f }, { unisonDetune, 20.0f }, { unisonWidth, 1.0f },
                                          { vibRate, 5.5f }, { gain, -13.2f } } },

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
                                          { voiceSpread, 0.3f },
                                          { gain, -13.6f } } },

        // Random LFO on a resonant filter: a new filter step every cycle (sample & hold).
        // A dark eighth-note ping-pong echo (250 ms) scatters the bleeps across the stereo field.
        { "Random Bleeps",  Cat::fx,    { { wave, Waveform::saw },
                                          { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.2f },
                                          { cutoff, 900.0f }, { resonance, 3.0f },
                                          { lfoShape, LfoShape::randomSteps }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 8.0f }, { lfoDepth, 0.6f },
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
                                          { unisonVoices, 2.0f }, { unisonDetune, 6.0f }, { unisonWidth, 0.5f },
                                          { vibRate, 5.5f }, { gain, -14.1f } } },   // the resonant band-pass peak is loud

        // Added in 1.2.0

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

        // The Minimoog bass of the Bee Gees' "Jive Talkin'" (after Syntorial's recipe): a saw with a square an octave
        // below, through a very resonant low-pass that snaps shut over half a second. Dry, mono.
        { "Jive Bass",      Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.001f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.02f },
                                          { cutoff, 300.0f }, { resonance, 2.9f }, { filterEnvAmount, 2.5f },
                                          { filterAttack, 0.01f }, { filterDecay, 0.5f }, { filterSustain, 0.0f }, { filterRelease, 0.05f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -14.0f } } },

        // The Synclavier bass of Depeche Mode's "Everything Counts" (after Syntorial's recipe): wide detuned saws
        // through a resonant low-pass that snaps shut in 350 ms, with a slight 20 ms fade-in, and a very short,
        // quiet echo that spreads it across the stereo field. The recipe's stereo unison: 4 saws, 12 cents, spread
        // across the stereo field. Mono.
        { "Everything Bass", Cat::bass, { { wave, Waveform::saw },
                                          { unisonVoices, 4.0f }, { unisonDetune, 12.0f }, { unisonWidth, 1.0f },
                                          { attack, 0.02f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.02f },
                                          { cutoff, 560.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.3f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.35f }, { filterSustain, 0.0f }, { filterRelease, 0.05f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 60.0f }, { delayFeedback, 0.0f }, { delayTone, 8000.0f }, { delayMix, 0.1f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -9.9f } } },

        // The Juno bass of Eurythmics' "Sweet Dreams (Are Made of This)" (after Syntorial's recipe): one pulse wave
        // whose width an LFO keeps moving (the smeared tone), fading out over half a second, with the Juno's slow
        // chorus I for the phasey swirl and a single short echo (a sixteenth at about 126 BPM). Mono.
        { "Sweet Dreams Bass", Cat::bass, { { wave, Waveform::pulse }, { pulseWidth, 0.5f },
                                          { attack, 0.001f }, { decay, 0.45f }, { sustain, 0.0f }, { release, 0.4f },
                                          { cutoff, 5000.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 4.2f }, { lfoDepth, 0.2f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.4f },
                                          { delayMode, DelayMode::stereo }, { delayTime, 119.0f }, { delayFeedback, 0.0f }, { delayTone, 6000.0f }, { delayMix, 0.1f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -11.4f } } },

        // The synth bass of Aretha Franklin's "Freeway Of Love" (after Syntorial's recipe): a saw with a quieter square
        // an octave below, through a resonant low-pass that the envelope sweeps down in 350 ms, which gives the
        // vocal "meeow". A fast chorus and a very short, quiet echo widen it. Mono.
        { "Freeway Bass",   Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.26f },
                                          { attack, 0.01f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.05f },
                                          { cutoff, 2100.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.9f }, { filterEnvAmount, 1.6f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.35f }, { filterSustain, 0.0f }, { filterRelease, 0.001f },
                                          { chorusRate, 2.0f }, { chorusDepth, 0.4f }, { chorusMix, 0.45f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 60.0f }, { delayFeedback, 0.0f }, { delayTone, 8000.0f }, { delayMix, 0.1f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -12.0f } } },

        // Classic analog bass voices (after a bank of starting points for analog synths), all Mono.
        // A saw with a square an octave below through the steep 24 dB filter, a little drive: the round, punchy
        // bass of the classic three-oscillator monosynth.
        { "Moog Bass",      Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.8f }, { release, 0.1f },
                                          { cutoff, 250.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.2f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.6f }, { filterSustain, 0.3f }, { filterRelease, 0.2f },
                                          { filterDrive, 0.25f }, { filterVelocity, 0.3f },
                                          { voiceMode, VoiceMode::mono },
                                          { filterEnvCurve, EnvCurve::analog }, { gain, -10.0f } } },

        // The small single-oscillator monosynth bass: a saw plus its square sub-oscillator an octave down, and a
        // short, snappy filter envelope. Play harder for more snap.
        { "SH-101 Bass",    Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.001f }, { decay, 0.3f }, { sustain, 0.7f }, { release, 0.05f },
                                          { cutoff, 350.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.6f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.1f }, { filterRelease, 0.1f },
                                          { filterVelocity, 0.4f },
                                          { voiceMode, VoiceMode::mono },
                                          { subWave, SubWave::square }, { subOctave, SubOctave::down2 }, { subMix, 0.25f },
                                          { filterEnvCurve, EnvCurve::analog }, { gain, -10.9f } } },

        // A dark saw with a lot of resonance: the filter envelope makes each note "squelch" down.
        { "Resonant Bass",  Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                          { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.6f }, { release, 0.08f },
                                          { cutoff, 200.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 3.5f }, { filterEnvAmount, 3.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.6f }, { filterSustain, 0.15f }, { filterRelease, 0.16f },
                                          { voiceMode, VoiceMode::mono },
                                          { filterEnvCurve, EnvCurve::analog }, { gain, -12.1f } } },

        // A hollow narrow pulse plus a quieter saw and a quick, velocity-driven filter blip: for funky, syncopated lines.
        { "Funky Bass",     Cat::bass,  { { wave, Waveform::pulse }, { pulseWidth, 0.3f }, { osc2Wave, Waveform::saw }, { osc2Detune, 3.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.001f }, { decay, 0.25f }, { sustain, 0.6f }, { release, 0.06f },
                                          { cutoff, 400.0f }, { resonance, 1.5f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.1f }, { filterRelease, 0.12f },
                                          { filterVelocity, 0.5f },
                                          { voiceMode, VoiceMode::mono },
                                          { filterEnvCurve, EnvCurve::analog }, { gain, -7.0f } } },

        // Two slightly detuned saws, a gentle filter envelope and a touch of chorus: the smooth 80s synth-pop bass.
        { "Synth Pop Bass", Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 6.0f }, { osc2Mix, 0.45f },
                                          { attack, 0.002f }, { decay, 0.35f }, { sustain, 0.7f }, { release, 0.12f },
                                          { cutoff, 500.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.2f }, { filterEnvAmount, 2.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.35f }, { filterSustain, 0.3f }, { filterRelease, 0.15f },
                                          { chorusRate, 0.8f }, { chorusDepth, 0.3f }, { chorusMix, 0.2f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -7.0f } } },

        // In the style of the synth bass of Harold Faltermeyer's "Axel F": a saw with a square sub an octave below (no
        // detune, so the low end stays tight), full sustain and a short release for crisp staccato notes, and a filter
        // that snaps open on each note and falls back low, with a touch of resonance for bite. A light chorus widens it.
        // Mono.
        { "Axel F Bass",    Cat::bass,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.001f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.06f },
                                          { cutoff, 300.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.8f }, { filterEnvAmount, 2.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.1f }, { filterRelease, 0.06f },
                                          { filterDrive, 0.2f }, { filterVelocity, 0.3f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.3f }, { chorusMix, 0.2f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -9.0f } } },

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
        { "Synth Brass",    Cat::brass, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 7.0f }, { osc2Mix, 0.5f },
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

        // The big 80s polysynth brass chords of Van Halen's "Jump": two detuned saws per voice, a 12 dB filter that opens
        // just after the note starts (the brassy edge), chords that keep their level while held, a light chorus and
        // a medium room. (Up to 1.3.1 this was a brighter sound without the filter sweep, fading while held.)
        { "Jump Brass",     Cat::brass, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 12.0f }, { osc2Mix, 0.5f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 5.0f }, { unisonWidth, 0.8f }, { voiceSpread, 0.35f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.004f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.3f }, { ampVelocity, 0.4f },
                                          { cutoff, 900.0f }, { resonance, 0.9f }, { filterVelocity, 0.1f }, { filterEnvAmount, 4.0f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.02f }, { filterDecay, 0.35f }, { filterSustain, 0.85f }, { filterRelease, 0.18f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.3f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.45f }, { reverbMix, 0.25f },
                                          { gain, -12.4f } } },

        // The soft, warm polysynth brass chords of Toto's "Africa" (after Syntorial's recipe, compared with its
        // reference recording): two saws a few cents apart through a dark 12 dB low-pass that swells open over
        // 150 ms (the soft brassy attack) and then closes very slowly while the chord is held, plus a slow chorus
        // and a medium room. Linear envelopes: the recipe's 10 s decays (5 s here, the longest) need them.
        { "Africa Brass",   Cat::brass, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 6.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.001f }, { decay, 5.0f }, { sustain, 0.0f }, { release, 0.3f },
                                          { cutoff, 450.0f }, { resonance, 1.0f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.15f }, { filterDecay, 5.0f }, { filterSustain, 0.2f }, { filterRelease, 0.3f },
                                          { chorusRate, 0.3f }, { chorusDepth, 0.5f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -11.4f } } },

        // The Juno lead of a-ha's "Take On Me" (after Syntorial's recipe): two square waves an octave apart, the upper
        // one a bit louder, bright and steady, with a short release. The recipe's unison (4 voices, 9 cents; the copies
        // start together, so every note has the same attack) and the Juno's chorus I. Mono, a touch of room.
        { "Take On Me Lead", Cat::lead, { { wave, Waveform::square }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.6f },
                                          { unisonVoices, 4.0f }, { unisonDetune, 9.0f }, { unisonWidth, 0.8f }, { unisonPhase, UnisonPhase::syncedStart },
                                          { attack, 0.001f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.24f },
                                          { cutoff, 7000.0f }, { resonance, 0.707f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.25f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.1f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -9.1f } } },

        // The lead of Bruce Springsteen's "Dancing In The Dark" (after Syntorial's recipe): one pulse wave with a
        // moving width (LFO), a soft 90 ms attack, and a filter and volume that settle slowly while the note is
        // held. Slow chorus and a medium room. Mono.
        { "Dancing Lead",   Cat::lead,  { { wave, Waveform::pulse }, { pulseWidth, 0.5f },
                                          { attack, 0.09f }, { decay, 3.0f }, { sustain, 0.3f }, { release, 0.45f },
                                          { cutoff, 1000.0f }, { resonance, 1.1f }, { filterEnvAmount, 1.6f },
                                          { filterAttack, 0.001f }, { filterDecay, 2.8f }, { filterSustain, 0.3f }, { filterRelease, 0.35f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 4.5f }, { lfoDepth, 0.55f },
                                          { chorusRate, 0.3f }, { chorusDepth, 0.5f }, { chorusMix, 0.25f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -12.0f } } },

        // The ARP Odyssey lead of ABBA's "Gimme! Gimme! Gimme!" (after Syntorial's recipe): a saw with a narrow pulse
        // an octave up (the recipe's 90 % width; 10 % sounds the same), a fast, shallow vibrato from the LFO, chorus
        // and a medium room. Legato with no glide, so overlapping notes change pitch without a new attack.
        { "Gimme Lead",     Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.1f }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.001f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.02f },
                                          { cutoff, 7000.0f }, { resonance, 0.9f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 8.0f }, { lfoDepth, 0.035f },
                                          { chorusRate, 1.0f }, { chorusDepth, 0.4f }, { chorusMix, 0.3f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { voiceMode, VoiceMode::legato },
                                          { gain, -10.0f } } },

        // Classic analog leads (after a bank of starting points for analog synths).
        // Two saws a few cents apart through the 24 dB filter with a little drive, gliding between overlapping
        // notes: the fat, singing monosynth lead. Add vibrato with the mod wheel.
        { "Minimoog Lead",  Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 5.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.005f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.2f },
                                          { cutoff, 1500.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.5f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 0.01f }, { filterDecay, 0.4f }, { filterSustain, 0.5f }, { filterRelease, 0.25f },
                                          { filterDrive, 0.3f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.05f },
                                          { gain, -12.0f } } },

        // A bright saw-and-square lead with a slight vibrato and a dotted-eighth echo (synced to the tempo).
        { "SH-101 Lead",    Cat::lead,  { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.002f }, { decay, 0.2f }, { sustain, 0.85f }, { release, 0.15f },
                                          { cutoff, 2000.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 2.0f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.4f }, { filterRelease, 0.15f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 5.5f }, { lfoDepth, 0.008f },
                                          { delayMode, DelayMode::pingPong }, { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.3f }, { delayMix, 0.15f },
                                          { voiceMode, VoiceMode::mono },
                                          { subWave, SubWave::square }, { subMix, 0.3f },
                                          { gain, -10.7f } } },

        // A mellow triangle with a little saw, a soft start and a gentle vibrato, in a small room.
        { "Soft Lead",      Cat::lead,  { { wave, Waveform::triangle }, { osc2Wave, Waveform::saw }, { osc2Detune, -4.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.08f }, { decay, 0.3f }, { sustain, 0.8f }, { release, 0.3f },
                                          { cutoff, 2500.0f }, { resonance, 0.707f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.08f }, { filterDecay, 0.3f }, { filterSustain, 0.7f }, { filterRelease, 0.3f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 5.0f }, { lfoDepth, 0.006f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { voiceMode, VoiceMode::mono },
                                          { gain, -10.0f } } },

        // A long glide between overlapping notes (detached notes don't glide), with a quarter-note echo.
        { "Portamento Lead", Cat::lead, { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.002f }, { decay, 0.25f }, { sustain, 0.9f }, { release, 0.2f },
                                          { cutoff, 1800.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 2.0f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.6f }, { filterRelease, 0.2f },
                                          { delayMode, DelayMode::stereo }, { delaySync, SyncDivision::quarter }, { delayFeedback, 0.25f }, { delayMix, 0.15f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.15f },
                                          { gain, -7.0f } } },

        // The Jupiter-8 lead of Harold Faltermeyer's "Axel F" (after Syntorial's recipe): a narrow pulse whose width
        // a triangle LFO sweeps once per quarter note, the recipe's 2-voice unison (4 cents apart, starting together,
        // half spread across the stereo field), a bright filter, a quick start and an eighth-note echo. Mono, with a
        // touch of glide.
        { "Axel F Lead",    Cat::lead,  { { wave, Waveform::pulse }, { pulseWidth, 0.25f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 2.0f }, { unisonWidth, 0.5f }, { unisonPhase, UnisonPhase::syncedStart },
                                          { attack, 0.01f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.07f },
                                          { cutoff, 6000.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoSync, SyncDivision::quarter }, { lfoDepth, 0.35f },
                                          { delayMode, DelayMode::pingPong }, { delaySync, SyncDivision::eighth }, { delayFeedback, 0.3f }, { delayMix, 0.3f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.02f },
                                          { gain, -15.4f } } },

        // Short, punchy brass chords: the filter snaps open and falls back fast. Play harder for more bite.
        // Four unison copies and a square sub an octave down make it full and wide.
        { "Brass Stab",     Cat::brass, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                                          { subWave, SubWave::square }, { subMix, 0.3f },
                                          { unisonVoices, 4.0f }, { unisonDetune, 10.0f }, { unisonWidth, 0.8f }, { voiceSpread, 0.3f },
                                          { attack, 0.005f }, { decay, 0.375f }, { sustain, 0.5f }, { release, 0.225f },
                                          { cutoff, 1600.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.0f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.02f }, { filterDecay, 0.4f }, { filterSustain, 0.2f }, { filterRelease, 0.3f },
                                          { filterVelocity, 0.4f },
                                          { reverbSize, 0.4f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { filterEnvCurve, EnvCurve::analog }, { ampEnvCurve, EnvCurve::analog }, { gain, -15.4f } } },

        // ---- Pad ----

        // Saw over a triangle an octave down, filtered low and drowned in a large, dark reverb.
        { "Dark Pad",       Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::triangle }, { osc2Octave, -1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.4f },
                                          { attack, 1.5f }, { decay, 2.0f }, { sustain, 0.9f }, { release, 2.5f },
                                          { cutoff, 350.0f }, { resonance, 0.8f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.1f }, { lfoDepth, 0.1f },
                                          { chorusRate, 0.3f }, { chorusDepth, 0.6f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.8f }, { reverbMix, 0.5f },
                                          { voiceSpread, 0.3f },
                                          { gain, -9.2f } } },

        // Band-pass filter on two detuned saws: an "aah"-like vowel. Deep chorus makes it a choir,
        // and a slow LFO moves the vowel a little.
        { "Choir Pad",      Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 10.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.9f }, { decay, 1.0f }, { sustain, 0.9f }, { release, 1.8f },
                                          { filterType, FilterType::bandPass }, { cutoff, 1000.0f }, { resonance, 1.5f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.3f }, { lfoDepth, 0.1f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.7f }, { chorusMix, 0.5f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.45f },
                                          { unisonVoices, 3.0f }, { unisonDetune, 7.0f }, { unisonWidth, 0.7f }, { voiceSpread, 0.3f },
                                          { vibRate, 5.0f }, { gain, -7.1f } } },

        // A slow filter envelope: every chord starts dark and opens over several seconds. Hold the keys.
        { "Sweep Pad",      Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.3f }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.5f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 2.0f },
                                          { cutoff, 200.0f }, { resonance, 2.0f }, { filterEnvAmount, 4.0f },
                                          { filterAttack, 4.0f }, { filterDecay, 4.0f }, { filterSustain, 0.3f }, { filterRelease, 2.0f },
                                          { chorusRate, 0.4f }, { chorusDepth, 0.6f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.4f },
                                          { gain, -16.0f } } },

        // An Alphaville "Forever Young" style pad: two saws a little apart (18 cents) for the wide 80s analog
        // thickness, through a warm low-pass with little resonance that blooms open over half a second, a smooth
        // fade-in and a long release so chords blend into each other. Lush chorus, a hall and a subtle echo.
        // (The original uses a steeper 24 dB filter; Northlight's is 12 dB, so the cutoff sits a bit lower.)
        // Ride the Cutoff knob (or automate it) across phrases for the opening swell.
        { "Forever Pad",    Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 18.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.35f }, { decay, 0.8f }, { sustain, 0.9f }, { release, 0.9f },
                                          { cutoff, 600.0f }, { resonance, 0.9f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.45f }, { filterDecay, 1.0f }, { filterSustain, 0.8f }, { filterRelease, 0.9f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.6f }, { chorusMix, 0.45f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.25f }, { delayTone, 3000.0f }, { delayMix, 0.1f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.4f }, { reverbMix, 0.4f },
                                          { unisonVoices, 4.0f }, { unisonDetune, 10.0f }, { unisonWidth, 1.0f }, { voiceSpread, 0.3f },
                                          { gain, -10.7f } } },

        // The Prophet-5 chords of Spandau Ballet's "True" (after Syntorial's recipe): two saws 9 cents apart, a soft
        // 60 ms start, and a filter that blooms and then slowly settles while the chord fades over several seconds,
        // which gives the gentle shimmer. Velocity sets the level. A 24 dB filter like the Prophet's; the recipe's
        // stereo spread is two unison copies, and Voice Spread makes the voices differ slightly, as on the original.
        { "True Pad",       Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 9.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.06f }, { decay, 5.0f }, { sustain, 0.0f }, { release, 0.03f },
                                          { cutoff, 1300.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 0.707f }, { filterEnvAmount, 2.4f },
                                          { filterAttack, 0.001f }, { filterDecay, 5.0f }, { filterSustain, 0.3f }, { filterRelease, 0.04f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 4.0f }, { unisonWidth, 0.5f }, { voiceSpread, 0.2f },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { gain, -9.6f } } },

        // An 80s Juno-60 style pad (after MusicRadar's walkthrough for TAL U-NO-LX): a string-like saw with the Juno's
        // square sub oscillator an octave down, a slow swell and long release, a slow LFO that makes the pitch waver
        // very slightly, and the Juno's chorus II. The Juno uses one envelope for volume and filter, with the filter
        // set to dip as the note swells: here the filter envelope copies the amp envelope with a negative amount.
        { "Juno Pad",       Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.8f }, { decay, 3.0f }, { sustain, 0.8f }, { release, 1.5f },
                                          { cutoff, 4200.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.0f }, { filterEnvAmount, -1.2f },
                                          { filterAttack, 0.8f }, { filterDecay, 3.0f }, { filterSustain, 0.8f }, { filterRelease, 1.5f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pitch }, { lfoRate, 0.4f }, { lfoDepth, 0.01f },
                                          { chorusMode, ChorusMode::two }, { chorusMix, 0.5f },
                                          { voiceSpread, 0.3f },
                                          { gain, -13.9f } } },

        // Analog pads and strings (after a bank of starting points for analog synths).
        // A triangle with a saw an octave below, a slow swell, a filter that breathes slowly, chorus and hall.
        // Three wide unison copies, analog curves, and half Key Track so high chord notes stay clear.
        { "Warm Pad",       Cat::pad,   { { wave, Waveform::triangle }, { osc2Wave, Waveform::saw }, { osc2Octave, -1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.5f },
                                          { unisonVoices, 3.0f }, { unisonDetune, 8.0f }, { unisonWidth, 0.7f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.8f }, { decay, 1.0f }, { sustain, 0.8f }, { release, 1.8f },
                                          { cutoff, 1200.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 0.9f }, { filterEnvAmount, 1.0f },
                                          { filterKeyTrack, 0.5f }, { filterEnvCurve, EnvCurve::analog },
                                          { filterAttack, 0.8f }, { filterDecay, 1.5f }, { filterSustain, 0.6f }, { filterRelease, 1.5f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.3f }, { lfoDepth, 0.08f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.5f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.7f }, { reverbDamping, 0.6f }, { reverbMix, 0.3f },
                                          { voiceSpread, 0.3f },
                                          { gain, -11.9f } } },

        // Saws an octave apart behind a resonant filter that slowly opens, and an LFO that sweeps it over two
        // bars (synced to the tempo). Hold a chord and let it move.
        { "Evolving Pad",   Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 8.0f }, { osc2Mix, 0.4f },
                                          { attack, 1.5f }, { decay, 2.0f }, { sustain, 0.8f }, { release, 3.0f },
                                          { cutoff, 500.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 2.0f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 3.0f }, { filterDecay, 3.0f }, { filterSustain, 0.5f }, { filterRelease, 3.0f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoSync, SyncDivision::twoBars }, { lfoDepth, 0.2f },
                                          { chorusRate, 0.3f }, { chorusDepth, 0.6f }, { chorusMix, 0.4f },
                                          { reverbSize, 0.85f }, { reverbDamping, 0.5f }, { reverbMix, 0.4f },
                                          { gain, -15.0f } } },

        // A soft triangle with a saw an octave up, slow attack and release, deep chorus, a dotted echo and a big hall.
        { "Dream Pad",      Cat::pad,   { { wave, Waveform::triangle }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 7.0f }, { osc2Mix, 0.45f },
                                          { attack, 1.2f }, { decay, 2.0f }, { sustain, 0.8f }, { release, 3.0f },
                                          { cutoff, 3000.0f }, { resonance, 0.8f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.2f }, { lfoDepth, 0.1f },
                                          { chorusRate, 0.4f }, { chorusDepth, 0.7f }, { chorusMix, 0.5f },
                                          { delayMode, DelayMode::pingPong }, { delaySync, SyncDivision::quarterDotted }, { delayFeedback, 0.4f },
                                          { delayTone, 4000.0f }, { delayMix, 0.2f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.4f }, { reverbMix, 0.45f },
                                          { gain, -16.0f } } },

        // Wide saws an octave apart, a resonant filter that drifts very slowly, long half-note echoes and a huge hall.
        { "Space Pad",      Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 9.0f }, { osc2Mix, 0.4f },
                                          { attack, 1.5f }, { decay, 2.0f }, { sustain, 0.7f }, { release, 4.0f },
                                          { cutoff, 700.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 2.5f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 2.0f }, { filterDecay, 3.0f }, { filterSustain, 0.4f }, { filterRelease, 4.0f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.08f }, { lfoDepth, 0.25f },
                                          { delayMode, DelayMode::pingPong }, { delaySync, SyncDivision::half }, { delayFeedback, 0.5f },
                                          { delayTone, 3000.0f }, { delayMix, 0.25f },
                                          { reverbSize, 0.95f }, { reverbDamping, 0.6f }, { reverbMix, 0.5f },
                                          { gain, -16.0f } } },

        // The 70s string machine: two saws wide apart, an open filter and a thick chorus ensemble.
        { "Vintage Strings", Cat::pad,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 12.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.3f }, { decay, 0.5f }, { sustain, 0.9f }, { release, 0.8f },
                                          { cutoff, 3500.0f }, { resonance, 0.707f }, { filterEnvAmount, 0.5f },
                                          { filterAttack, 0.3f }, { filterDecay, 0.5f }, { filterSustain, 0.8f }, { filterRelease, 0.8f },
                                          { chorusRate, 0.6f }, { chorusDepth, 0.8f }, { chorusMix, 0.5f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.3f },
                                          { unisonVoices, 4.0f }, { unisonDetune, 8.0f }, { unisonWidth, 0.8f }, { voiceSpread, 0.3f },
                                          { gain, -11.8f } } },

        // Short string chords with an octave on top: the filter opens on each hit and settles back.
        // Three detuned, wide unison copies and the Juno's chorus I for a string-section feel.
        { "String Stab",    Cat::pad,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 6.0f }, { osc2Mix, 0.4f },
                                          { unisonVoices, 3.0f }, { unisonDetune, 12.0f }, { unisonWidth, 0.8f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.01f }, { decay, 0.4f }, { sustain, 0.3f }, { release, 0.35f },
                                          { cutoff, 2500.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 0.8f }, { filterEnvAmount, 1.5f },
                                          { filterKeyTrack, 0.5f }, { filterEnvCurve, EnvCurve::analog },
                                          { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.4f }, { filterRelease, 0.25f },
                                          { chorusMode, ChorusMode::one }, { chorusRate, 0.5f }, { chorusDepth, 0.5f }, { chorusMix, 0.5f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.25f },
                                          { gain, -8.8f } } },

        // Strings with a fast tremolo in sixteenth notes (the LFO on volume, synced to the tempo).
        { "Tremolo Strings", Cat::pad,  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 5.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.2f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.5f },
                                          { cutoff, 3000.0f }, { resonance, 0.707f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::volume }, { lfoSync, SyncDivision::sixteenth }, { lfoDepth, 0.6f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.5f }, { chorusMix, 0.3f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.3f },
                                          { gain, -14.0f } } },

        // ---- Keys ----

        // Sine with a quiet triangle an octave up, fading like a struck tine. A gentle tremolo from the LFO
        // and some chorus give the classic electric piano wobble. Harder notes are brighter.
        { "E-Piano",        Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::triangle }, { osc2Octave, 1.0f }, { osc2Detune, 2.0f }, { osc2Mix, 0.25f },
                                          { attack, 0.002f }, { decay, 2.7f }, { sustain, 0.25f }, { release, 0.6f },
                                          { cutoff, 3000.0f }, { resonance, 0.707f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 1.2f }, { filterSustain, 0.0f }, { filterRelease, 0.8f },
                                          { filterVelocity, 0.4f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::volume }, { lfoRate, 4.5f }, { lfoDepth, 0.2f },
                                          { chorusRate, 0.5f }, { chorusDepth, 0.4f }, { chorusMix, 0.3f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 1.0f }, { gain, -10.7f } } },

        // Narrow pulse through a resonant filter that snaps shut: the funky, percussive clavinet.
        // Velocity on the filter: play harder for more snap.
        { "Clav",           Cat::keys,  { { wave, Waveform::pulse }, { pulseWidth, 0.15f },
                                          { attack, 0.001f }, { decay, 0.75f }, { sustain, 0.3f }, { release, 0.075f },
                                          { cutoff, 1200.0f }, { resonance, 2.0f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.1f }, { filterRelease, 0.1f },
                                          { filterVelocity, 0.6f },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 1.0f }, { gain, -21.0f } } },

        // Two sines an octave and a fifth apart that ring on after the key is released: bells.
        // A long, bright reverb.
        { "Bells",          Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 1.0f }, { osc2Semi, 7.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.001f }, { decay, 4.5f }, { sustain, 0.0f }, { release, 3.75f },
                                          { cutoff, 6000.0f }, { resonance, 0.707f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.3f }, { reverbMix, 0.35f },
                                          { ampEnvCurve, EnvCurve::analog }, { gain, -10.9f } } },

        // Triangle with a sine two octaves up, short and tinkling: a music box. Soft notes stay fairly loud
        // (Amp Velocity 50 %), as on the real thing.
        { "Music Box",      Cat::keys,  { { wave, Waveform::triangle }, { osc2Wave, Waveform::sine }, { osc2Octave, 2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 1.35f }, { sustain, 0.0f }, { release, 1.35f },
                                          { cutoff, 8000.0f }, { resonance, 0.707f }, { ampVelocity, 0.5f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.4f }, { reverbMix, 0.3f },
                                          { ampEnvCurve, EnvCurve::analog }, { gain, -9.1f } } },

        // The keys of Boards of Canada's "Turquoise Hexagon Sun" (after Syntorial's recipe): two sines 2 cents apart
        // that beat slowly against each other, fading over several seconds, in a big reverb. Velocity sets the level.
        { "Turquoise Keys", Cat::keys,  { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Detune, 2.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.001f }, { decay, 5.0f }, { sustain, 0.0f }, { release, 5.0f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.5f }, { reverbMix, 0.3f },
                                          { ampEnvCurve, EnvCurve::analog }, { gain, -11.2f } } },

        // The keys of Erasure's "A Little Respect" (after Syntorial's recipe; the original is probably a processed
        // piano sample): bright square waves that drop quickly to a low sustain, like a struck note, in a small room.
        // The recipe's stereo unison: 4 voices, 15 cents, spread across the stereo field.
        { "Respect Keys",   Cat::keys,  { { wave, Waveform::square },
                                          { unisonVoices, 4.0f }, { unisonDetune, 15.0f }, { unisonWidth, 1.0f },
                                          { attack, 0.001f }, { decay, 0.25f }, { sustain, 0.2f }, { release, 0.3f },
                                          { cutoff, 7000.0f }, { resonance, 0.707f },
                                          { reverbSize, 0.3f }, { reverbDamping, 0.5f }, { reverbMix, 0.3f },
                                          { gain, -15.2f } } },

        // A square with a square an octave up, a bright filter and a note that dies away on its own: a harpsichord.
        // Velocity barely changes the level, as on the real instrument.
        { "Harpsichord",    Cat::keys,  { { wave, Waveform::pulse }, { pulseWidth, 0.35f }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.45f },
                                          { attack, 0.001f }, { decay, 1.8f }, { sustain, 0.0f }, { release, 0.3f },
                                          { cutoff, 4500.0f }, { resonance, 1.0f }, { filterEnvAmount, 1.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.6f }, { filterSustain, 0.2f }, { filterRelease, 0.4f },
                                          { ampVelocity, 0.2f },
                                          { reverbSize, 0.4f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { gain, -19.1f } } },

        // ---- Pluck ----

        // Two detuned saws and a filter that closes fast: the bright pluck of pop and trance chords.
        { "Bright Pluck",   Cat::pluck, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 9.0f }, { osc2Mix, 0.4f },
                                          { attack, 0.001f }, { decay, 0.525f }, { sustain, 0.0f }, { release, 0.45f },
                                          { cutoff, 600.0f }, { resonance, 1.3f }, { filterEnvAmount, 3.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.0f }, { filterRelease, 0.6f },
                                          { filterVelocity, 0.4f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { ampEnvCurve, EnvCurve::analog }, { filterKeyTrack, 1.0f }, { gain, -13.1f } } },

        // Triangle with a quiet sine an octave up that rings for a long time, in a large hall: a harp.
        { "Harp",           Cat::pluck, { { wave, Waveform::triangle }, { osc2Wave, Waveform::sine }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                          { attack, 0.001f }, { decay, 3.75f }, { sustain, 0.0f }, { release, 1.8f },
                                          { cutoff, 2500.0f }, { resonance, 0.707f }, { filterEnvAmount, 1.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.8f }, { filterSustain, 0.0f }, { filterRelease, 2.4f },
                                          { reverbSize, 0.75f }, { reverbDamping, 0.5f }, { reverbMix, 0.35f },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 1.0f }, { gain, -9.8f } } },

        // A sine with a quiet one two octaves up (the overtone of a marimba bar), short and woody.
        { "Marimba",        Cat::pluck, { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                                          { attack, 0.001f }, { decay, 0.75f }, { sustain, 0.0f }, { release, 0.6f },
                                          { cutoff, 5000.0f }, { resonance, 0.707f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.18f },
                                          { ampEnvCurve, EnvCurve::analog }, { gain, -10.4f } } },

        // A short pluck into a long ping-pong echo (dotted eighths at 120 BPM): play a few notes and let
        // the echoes make the pattern.
        { "Echo Pluck",     Cat::pluck, { { wave, Waveform::square }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 4.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.375f }, { sustain, 0.0f }, { release, 0.3f },
                                          { cutoff, 900.0f }, { resonance, 1.5f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f }, { filterRelease, 0.4f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.55f }, { delayTone, 3500.0f }, { delayMix, 0.35f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { ampEnvCurve, EnvCurve::analog }, { gain, -13.6f } } },

        // A square with a saw an octave up, plucked by a fast 24 dB filter envelope, with a dotted-eighth echo.
        { "Synth Pluck",    Cat::pluck, { { wave, Waveform::square }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.45f }, { sustain, 0.0f }, { release, 0.375f },
                                          { cutoff, 400.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.5f }, { filterEnvAmount, 4.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f }, { filterRelease, 0.3f },
                                          { filterVelocity, 0.3f },
                                          { delayMode, DelayMode::pingPong }, { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.35f }, { delayMix, 0.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { ampEnvCurve, EnvCurve::analog }, { gain, -16.5f } } },

        // A short triangle hit with a little noise and a tiny pitch drop: percussive synth tones for rhythmic parts.
        { "Percussive Synth", Cat::pluck, { { wave, Waveform::triangle }, { osc2Wave, Waveform::noise }, { osc2Mix, 0.1f },
                                          { attack, 0.001f }, { decay, 0.15f }, { sustain, 0.0f }, { release, 0.1f },
                                          { cutoff, 600.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.5f }, { filterEnvAmount, 3.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.1f }, { filterSustain, 0.0f }, { filterRelease, 0.1f },
                                          { pitchEnvAmount, 2.0f }, { pitchEnvDecay, 0.03f },
                                          { reverbSize, 0.4f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { gain, -16.0f } } },

        // ---- Drums ----

        // After the classic analog drum machine kick: a sine whose pitch drops two octaves in about 25 ms. The drop
        // is so fast that it's heard as the click and thump of the attack rather than as a slide ("boing"); then
        // the deep body booms on for most of a second. Some drive adds harmonics, so the kick is heard on small
        // speakers too. Osc 2 (a sine two octaves down, mixed at 100 %) is what's heard, so the kick plays two
        // octaves below the key: C3 plays C1; around G3-A#3 gives the original's 49-58 Hz. Velocity sets the level.
        // Mono, like the one kick voice of a drum machine: each hit cuts off the one before.
        { "Analog Kick",    Cat::drums, { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, -2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 1.0f },
                                          { attack, 0.001f }, { decay, 1.2f }, { sustain, 0.0f }, { release, 1.2f },
                                          { pitchEnvAmount, 24.0f }, { pitchEnvDecay, 0.025f },
                                          { filterDrive, 0.3f },
                                          { voiceMode, VoiceMode::mono },
                                          { ampEnvCurve, EnvCurve::analog }, { gain, -4.3f } } },

        // After the analog drum machine tom: a pure sine that drops only a little in pitch ("tonk", not "boing")
        // and dies away quickly. A touch of noise through a low-pass filter far above the tom's pitch gives the
        // attack click (the filter opens for 25 ms) and then a dark "air" at the edge of hearing. No reverb.
        // Tuned to the key played: low tom around F#2, mid around C#3, high around F#3. Play harder for more click.
        { "Analog Tom",     Cat::drums, { { wave, Waveform::sine }, { osc2Wave, Waveform::noise }, { osc2Mix, 0.06f },
                                          { attack, 0.001f }, { decay, 0.375f }, { sustain, 0.0f }, { release, 0.375f },
                                          { pitchEnvAmount, 3.0f }, { pitchEnvDecay, 0.1f },
                                          { cutoff, 700.0f }, { resonance, 0.707f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.05f }, { filterSustain, 0.0f }, { filterRelease, 0.1f },
                                          { filterVelocity, 0.3f },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { gain, -11.0f } } },

        // After the classic analog drum machine snare: a sine body tone with a quick little pitch drop for punch,
        // and white noise for the snares, both through a high-pass filter low enough to keep the tone but take
        // the rumble out of the noise. Short and snappy. The original also has a second tone an octave up and
        // lets the noise ring longer than the tone; Northlight's two oscillators and one amp envelope can't do
        // both. Tuned to the key played: around A#3 (the original's 238 Hz body); higher keys give tighter snares.
        { "Analog Snare",   Cat::drums, { { wave, Waveform::sine }, { osc2Wave, Waveform::noise }, { osc2Mix, 0.55f },
                                          { attack, 0.001f }, { decay, 0.27f }, { sustain, 0.0f }, { release, 0.27f },
                                          { pitchEnvAmount, 4.0f }, { pitchEnvDecay, 0.03f },
                                          { filterType, FilterType::highPass }, { cutoff, 180.0f }, { resonance, 0.707f },
                                          { ampEnvCurve, EnvCurve::analog }, { gain, -9.7f } } },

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

        // Saws an octave apart behind a very resonant 24 dB filter that sweeps slowly up and down, with echoes:
        // a science-fiction drone. Hold a note or chord.
        { "Sci-Fi Sweep",   Cat::fx,    { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.5f },
                                          { attack, 0.4f }, { decay, 0.5f }, { sustain, 0.9f }, { release, 2.0f },
                                          { cutoff, 200.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 3.5f }, { filterEnvAmount, 2.0f },
                                          { filterAttack, 2.0f }, { filterDecay, 2.0f }, { filterSustain, 0.7f }, { filterRelease, 2.0f },
                                          { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.15f }, { lfoDepth, 0.35f },
                                          { delayMode, DelayMode::pingPong }, { delaySync, SyncDivision::quarter }, { delayFeedback, 0.5f }, { delayMix, 0.3f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.4f }, { reverbMix, 0.4f },
                                          { gain, -16.0f } } },

        // Dark noise chopped by a fast square LFO on the volume: helicopter blades. Lower keys don't change it much;
        // the Cutoff knob makes it nearer or further away.
        { "Helicopter",     Cat::fx,    { { wave, Waveform::noise },
                                          { attack, 0.5f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 1.0f },
                                          { cutoff, 800.0f }, { resonance, 2.0f },
                                          { lfoShape, LfoShape::square }, { lfoTarget, LfoTarget::volume }, { lfoRate, 14.0f }, { lfoDepth, 0.9f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -8.0f } } },

        // A riser: the pitch climbs an octave and the filter opens over about five seconds. Hold the key until it peaks.
        { "Rising Sweep",   Cat::fx,    { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.5f },
                                          { attack, 3.0f }, { decay, 1.0f }, { sustain, 1.0f }, { release, 1.5f },
                                          { cutoff, 150.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 2.0f }, { filterEnvAmount, 5.0f },
                                          { filterAttack, 5.0f }, { filterDecay, 1.0f }, { filterSustain, 1.0f }, { filterRelease, 1.5f },
                                          { pitchEnvAmount, -12.0f }, { pitchEnvDecay, 5.0f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.4f },
                                          { gain, -16.0f } } },

        // ---- Added in 1.3.0 ----

        // A synthwave bass in the style of the Korg Polysix's "Fat Line": saw plus a square an octave down,
        // a 24 dB filter that opens five octaves and closes with the Analog curve (bright for the first 100 ms, then
        // the bite), lightly driven, with chorus and a very short ping-pong echo for width. A sine sub an octave
        // down gives it the Polysix's deep low end.
        { "Synthwave Bass", Cat::bass,       { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.4f },
                                          { subWave, SubWave::sine }, { subMix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.32f }, { sustain, 0.0f }, { release, 0.21f },
                                          { cutoff, 339.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 0.707f }, { filterDrive, 0.2f },
                                          { filterEnvAmount, 5.0f }, { filterVelocity, 0.3f }, { filterEnvCurve, EnvCurve::analog },
                                          { filterAttack, 0.001f }, { filterDecay, 0.47f }, { filterSustain, 0.0f }, { filterRelease, 0.45f },
                                          { chorusRate, 0.8f }, { chorusDepth, 0.3f }, { chorusMix, 0.48f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 19.8f }, { delayFeedback, 0.35f }, { delayTone, 6100.0f }, { delayMix, 0.36f },
                                          { gain, -13.1f } } },

        // A wide unison bass in the style of the Korg Polysix's "Fat Line" (tuned against a recording of it): six
        // stacked voices on one note, each a saw with a square an octave down, spread across the stereo field and
        // drifting apart a little (Voice Spread), plus a centred sine sub. The Analog envelopes close the 24 dB filter
        // within 150 ms and end the note at about half a second, on every key (Key Track 50 %).
        { "Fat Line Bass", Cat::bass,     { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                       { subWave, SubWave::sine }, { subMix, 0.2f },
                                       { voiceMode, VoiceMode::mono }, { unisonVoices, 6.0f }, { unisonDetune, 0.0f }, { unisonWidth, 1.0f },
                                       { voiceSpread, 0.3f },
                                       { ampEnvCurve, EnvCurve::analog }, { attack, 0.001f }, { decay, 0.5f }, { sustain, 0.0f }, { release, 0.42f },
                                       { ampVelocity, 0.15f },
                                       { cutoff, 330.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 0.707f }, { filterKeyTrack, 0.5f },
                                       { filterEnvAmount, 5.0f }, { filterVelocity, 0.0f }, { filterEnvCurve, EnvCurve::analog },
                                       { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.0f }, { filterRelease, 0.42f },
                                       { gain, -7.7f } } },
        // A trance-style supersaw for chords: two saws, each stacked eight times and detuned 25 cents across the
        // stereo field, with a bright filter and a ping-pong delay.
        { "Supersaw Chords", Cat::brass,{ { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 7.0f }, { osc2Mix, 0.5f },
                                          { unisonVoices, 8.0f }, { unisonDetune, 25.0f }, { unisonWidth, 1.0f }, { voiceSpread, 0.2f },
                                          { attack, 0.005f }, { decay, 0.5f }, { sustain, 0.8f }, { release, 0.4f },
                                          { cutoff, 7000.0f }, { resonance, 0.707f }, { filterEnvAmount, 0.5f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.6f }, { filterRelease, 0.4f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.3f }, { delayTone, 5000.0f }, { delayMix, 0.15f },
                                          { reverbSize, 0.7f }, { reverbDamping, 0.4f }, { reverbMix, 0.3f },
                                          { gain, -13.2f } } },
        // 80s polysynth strings: one saw per voice (two lightly detuned copies), a slow Analog attack, a soft
        // low-pass that follows the keyboard, and Chorus II doing most of the work.
        { "80s Strings",    Cat::pad,   { { wave, Waveform::saw },
                                          { unisonVoices, 2.0f }, { unisonDetune, 5.0f }, { unisonWidth, 0.6f }, { voiceSpread, 0.4f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.25f }, { decay, 0.5f }, { sustain, 1.0f }, { release, 0.7f },
                                          { cutoff, 2800.0f }, { resonance, 0.707f }, { filterKeyTrack, 0.5f },
                                          { chorusMode, ChorusMode::two }, { chorusMix, 0.5f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.3f },
                                          { gain, -13.4f } } },
        // Big polysynth brass in the style of the late-70s American polysynths: two saws per voice with a little
        // unison, a 12 dB filter that opens with a short swell (the "blat"), Analog envelopes and Voice Spread so
        // no two notes sound quite alike.
        { "Stacked Brass",  Cat::brass, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 6.0f }, { unisonWidth, 0.6f }, { voiceSpread, 0.5f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.03f }, { decay, 0.5f }, { sustain, 0.85f }, { release, 0.3f },
                                          { cutoff, 500.0f }, { resonance, 0.8f }, { filterKeyTrack, 0.5f }, { filterEnvAmount, 3.0f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterVelocity, 0.3f },
                                          { filterAttack, 0.08f }, { filterDecay, 0.6f }, { filterSustain, 0.5f }, { filterRelease, 0.3f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -13.0f } } },
        // A rave hoover: two saws an octave apart, stacked eight times and detuned 40 cents, sliding
        // between legato notes and scooping up into each new one (Pitch Env from 5 semitones below).
        { "Rave Hoover",    Cat::lead, { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.5f },
                                          { unisonVoices, 8.0f }, { unisonDetune, 40.0f }, { unisonWidth, 1.0f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.12f }, { pitchEnvAmount, -5.0f }, { pitchEnvDecay, 0.15f },
                                          { attack, 0.005f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.25f },
                                          { cutoff, 5000.0f }, { resonance, 0.707f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -15.3f } } },
        // A clean, deep bass for under a mix: a sine with the sine sub an octave down and a little saw on top
        // so it still shows on small speakers. Key Track keeps every note equally bright; a short filter bump and
        // light drive mark each note, and overlapping notes glide (Legato).
        { "Deep Sub Bass",  Cat::bass, { { wave, Waveform::sine }, { osc2Wave, Waveform::saw }, { osc2Detune, 0.0f }, { osc2Mix, 0.15f },
                                          { subWave, SubWave::sine }, { subMix, 0.5f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.04f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.002f }, { decay, 1.2f }, { sustain, 0.6f }, { release, 0.15f },
                                          { cutoff, 400.0f }, { resonance, 0.707f }, { filterKeyTrack, 1.0f }, { filterDrive, 0.15f },
                                          { filterEnvAmount, 1.0f }, { filterEnvCurve, EnvCurve::analog },
                                          { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.0f },
                                          { gain, -13.5f } } },
        // Bright poly keys on Chorus I+II, the fast, shimmering vibrato mode of the Juno-60's chorus.
        { "Vibrato Keys",   Cat::keys, { { wave, Waveform::square }, { osc2Wave, Waveform::saw }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.003f }, { decay, 1.5f }, { sustain, 0.6f }, { release, 0.3f },
                                          { cutoff, 3500.0f }, { resonance, 0.707f }, { filterKeyTrack, 0.5f }, { filterEnvAmount, 1.0f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.6f }, { filterSustain, 0.3f }, { filterRelease, 0.3f },
                                          { chorusMode, ChorusMode::oneAndTwo }, { chorusMix, 0.5f },
                                          { reverbSize, 0.4f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                                          { gain, -11.0f } } },
        // Wide pluck chords with a hard attack: six unison copies that start in phase (Sync), a 24 dB filter
        // that snaps shut, and Key Track so high notes stay bright.
        { "Future Pluck",   Cat::pluck, { { wave, Waveform::saw },
                                          { unisonVoices, 6.0f }, { unisonDetune, 18.0f }, { unisonWidth, 1.0f }, { unisonPhase, UnisonPhase::syncedStart },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.001f }, { decay, 0.6f }, { sustain, 0.0f }, { release, 0.3f },
                                          { cutoff, 600.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.0f }, { filterKeyTrack, 1.0f }, { filterEnvAmount, 4.0f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.35f }, { filterSustain, 0.0f }, { filterRelease, 0.3f },
                                          { filterVelocity, 0.3f },
                                          { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.3f }, { delayTone, 4000.0f }, { delayMix, 0.15f },
                                          { reverbSize, 0.6f }, { reverbDamping, 0.5f }, { reverbMix, 0.25f },
                                          { gain, -16.4f } } },
        // An all-round late-70s polysynth: saw and pulse, Analog envelopes, Chorus I and a high Voice Spread,
        // so no two notes sound quite alike.
        { "Vintage Poly",   Cat::keys, { { wave, Waveform::saw }, { osc2Wave, Waveform::pulse }, { osc2Detune, 5.0f }, { osc2Mix, 0.4f },
                                          { voiceSpread, 0.8f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.01f }, { decay, 1.0f }, { sustain, 0.7f }, { release, 0.4f },
                                          { cutoff, 1200.0f }, { resonance, 1.2f }, { filterKeyTrack, 0.5f }, { filterEnvAmount, 2.0f }, { filterVelocity, 0.4f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.005f }, { filterDecay, 0.8f }, { filterSustain, 0.4f }, { filterRelease, 0.4f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.5f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                                          { gain, -11.4f } } },

        // Presets modified by Lukas Lundh (https://www.lukaslundh.com/), added in 1.3.1: his versions of factory and other
        // presets, in a submenu of their own. The volume is a little lower than his in Echo Pluck Bell,
        // Forever Pad 4, Future Pluck 2 and Pulsing Saws, which clipped on big chords.
        // Two saws stacked five times with a square sub, through the 24 dB filter. The filter opens over 200 ms and
        // slowly closes again: a swelling 80s brass. A little chorus, echo and reverb.
        { "80s Brass", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 422.3f }, { resonance, 0.707f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.2035f }, { filterDecay, 1.708f }, { chorusMix, 0.2f }, { delayMix, 0.096f },
                                          { reverbMix, 0.204f }, { gain, -16.9f }, { filterVelocity, 0.188f },
                                          { filterSlope, FilterSlope::db24 }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.524f },
                                          { unisonVoices, 5.0f }, { unisonDetune, 9.5f }, { unisonWidth, 0.8f }, { subMix, 0.412f } } },
        // 80s Brass with a faster filter swell, a brighter cutoff and Voice Spread, without chorus and echo.
        { "80s Brass 2", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001524f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 514.7f }, { resonance, 0.707f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.102f }, { filterDecay, 1.708f }, { reverbMix, 0.144f }, { gain, -16.9f },
                                          { filterVelocity, 0.188f }, { filterSlope, FilterSlope::db24 }, { filterEnvCurve, EnvCurve::analog },
                                          { filterKeyTrack, 0.524f }, { unisonVoices, 5.0f }, { unisonDetune, 5.1f }, { unisonWidth, 0.8f },
                                          { voiceSpread, 0.5f } } },
        // 80s Brass 2 with a slower swell (400 ms) and a loud ping-pong echo.
        { "80s Brass 3", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001524f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 514.7f }, { resonance, 0.707f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.3937f }, { filterDecay, 1.708f }, { delayMix, 0.38f }, { reverbMix, 0.144f },
                                          { gain, -16.9f }, { filterVelocity, 0.188f }, { filterSlope, FilterSlope::db24 },
                                          { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.524f }, { unisonVoices, 5.0f },
                                          { unisonDetune, 5.1f }, { unisonWidth, 0.8f }, { voiceSpread, 0.5f } } },
        // 80s Brass 3 with a quicker swell and the unison copies in the centre (Width 0).
        { "80s Brass 4", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001524f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 514.7f }, { resonance, 0.707f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.1436f }, { filterDecay, 1.708f }, { delayMix, 0.38f }, { reverbMix, 0.144f },
                                          { gain, -16.9f }, { filterVelocity, 0.188f }, { filterSlope, FilterSlope::db24 },
                                          { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.524f }, { unisonVoices, 5.0f },
                                          { unisonDetune, 6.0f }, { unisonWidth, 0.0f }, { voiceSpread, 0.5f } } },
        // A punchy brass: the filter snaps open and stays half open while the note is held. Some echo.
        { "80s Brass 5", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001524f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 514.7f }, { resonance, 0.707f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.0372f }, { filterDecay, 5.0f }, { filterSustain, 0.456f }, { delayMix, 0.2f },
                                          { reverbMix, 0.144f }, { gain, -16.9f }, { filterVelocity, 0.188f },
                                          { filterSlope, FilterSlope::db24 }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.524f },
                                          { unisonVoices, 5.0f }, { unisonDetune, 6.0f }, { unisonWidth, 0.0f }, { voiceSpread, 0.6f } } },
        // 80s Brass 5 without echo and reverb.
        { "80s Brass 5 No FX", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001524f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 514.7f }, { resonance, 0.707f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.0372f }, { filterDecay, 5.0f }, { filterSustain, 0.456f }, { gain, -16.9f },
                                          { filterVelocity, 0.188f }, { filterSlope, FilterSlope::db24 }, { filterEnvCurve, EnvCurve::analog },
                                          { filterKeyTrack, 0.524f }, { unisonVoices, 5.0f }, { unisonDetune, 6.0f }, { unisonWidth, 0.0f },
                                          { voiceSpread, 0.6f } } },
        // 80s Brass 5 through the 12 dB filter with a little more resonance and less Key Track, dry.
        { "80s Brass 6 No FX", Cat::lukas, { { osc2Detune, 5.4f }, { osc2Mix, 0.504f }, { attack, 0.001524f }, { decay, 5.0f }, { sustain, 0.0f },
                                          { release, 0.08f }, { cutoff, 514.7f }, { resonance, 0.8445f }, { filterEnvAmount, 4.44f },
                                          { filterAttack, 0.0372f }, { filterDecay, 5.0f }, { filterSustain, 0.456f }, { gain, -13.06f },
                                          { filterVelocity, 0.188f }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.228f },
                                          { unisonVoices, 5.0f }, { unisonDetune, 6.0f }, { unisonWidth, 0.0f }, { voiceSpread, 0.6f } } },
        // A sine with a square an octave and a fifth up, stacked four times, that rings on after the key is released.
        // An echo and a long, bright reverb.
        { "Bells 2",    Cat::lukas,  { { wave, Waveform::sine }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Semi, 7.0f },
                                          { osc2Detune, 0.0f }, { osc2Mix, 0.502f }, { attack, 0.001f }, { decay, 4.5f }, { sustain, 0.0f },
                                          { release, 2.767f }, { cutoff, 6000.0f }, { delayMix, 0.228f }, { reverbSize, 0.8f },
                                          { reverbDamping, 0.3f }, { reverbMix, 0.35f }, { gain, -17.43f }, { ampEnvCurve, EnvCurve::analog },
                                          { unisonVoices, 4.0f }, { unisonDetune, 8.4f } } },
        // Two saws stacked six times, mono with a short glide and some Drive. An eighth-note echo follows the tempo.
        { "Classic Lead Drive", Cat::lukas, { { osc2Mix, 0.504f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.07f }, { cutoff, 1389.0f },
                                          { filterEnvAmount, 2.28f }, { filterDecay, 1.13f }, { filterSustain, 0.776f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoDepth, 0.35f },
                                          { chorusMix, 0.196f }, { delayFeedback, 0.3f }, { delayMix, 0.124f }, { gain, -18.86f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.02f }, { filterDrive, 0.5f },
                                          { lfoSync, SyncDivision::quarter }, { delaySync, SyncDivision::eighth }, { unisonVoices, 6.0f },
                                          { unisonDetune, 6.1f }, { unisonWidth, 0.704f } } },
        // Classic Lead Drive with a pulse an octave up instead of the second saw; the LFO moves its width.
        { "Classic Lead 2", Cat::lukas, { { osc2Wave, Waveform::pulse }, { osc2Octave, 1.0f }, { osc2Mix, 0.504f }, { decay, 0.1f },
                                          { sustain, 1.0f }, { release, 0.07f }, { cutoff, 1389.0f }, { filterEnvAmount, 2.28f },
                                          { filterDecay, 1.13f }, { filterSustain, 0.776f }, { vibRate, 7.436f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 3.038f },
                                          { lfoDepth, 0.35f }, { delayFeedback, 0.3f }, { delayMix, 0.124f }, { gain, -17.51f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.02f }, { filterDrive, 0.5f },
                                          { delaySync, SyncDivision::eighth }, { unisonVoices, 6.0f }, { unisonDetune, 6.1f },
                                          { unisonWidth, 0.704f } } },
        // Classic Lead 2 with a square, and the pulse two octaves up.
        { "Classic Lead 3", Cat::lukas, { { wave, Waveform::square }, { osc2Wave, Waveform::pulse }, { osc2Octave, 2.0f }, { osc2Mix, 0.504f },
                                          { attack, 0.001f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.07f }, { cutoff, 1389.0f },
                                          { filterEnvAmount, 2.28f }, { filterDecay, 1.13f }, { filterSustain, 0.776f }, { vibRate, 7.436f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 3.038f },
                                          { lfoDepth, 0.35f }, { delayFeedback, 0.3f }, { delayMix, 0.124f }, { gain, -18.28f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.02f }, { filterDrive, 0.5f },
                                          { delaySync, SyncDivision::eighth }, { unisonVoices, 2.0f }, { unisonDetune, 1.5f },
                                          { unisonWidth, 0.844f }, { unisonPhase, UnisonPhase::syncedStart }, { voiceSpread, 0.368f } } },
        // Downsweep with eight unison copies, a brighter start and more resonance, falling into a long quarter-triplet
        // ping-pong echo that follows the tempo.
        { "Downsweep 2", Cat::lukas, { { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.005f }, { decay, 1.5f }, { sustain, 0.5f }, { release, 0.4f }, { cutoff, 6830.0f },
                                          { resonance, 3.235f }, { filterEnvAmount, -3.6f }, { filterAttack, 0.001f }, { filterDecay, 1.416f },
                                          { filterSustain, 0.0f }, { filterRelease, 0.4f }, { chorusMix, 0.304f }, { delayFeedback, 0.7028f },
                                          { delayMix, 0.448f }, { reverbMix, 0.304f }, { gain, -14.5f },
                                          { delaySync, SyncDivision::quarterTriplet }, { unisonVoices, 8.0f }, { unisonDetune, 10.4f },
                                          { unisonWidth, 0.568f } } },
        // Two squares 10 cents apart, stacked four times, plucked by the filter, into Chorus I and a long ping-pong echo.
        { "Echo Pluck 2", Cat::lukas, { { wave, Waveform::square }, { osc2Wave, Waveform::square }, { osc2Detune, 10.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.375f }, { sustain, 0.0f }, { cutoff, 900.0f }, { resonance, 1.5f },
                                          { filterEnvAmount, 3.0f }, { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f },
                                          { filterRelease, 0.4f }, { delayFeedback, 0.55f }, { delayTone, 3500.0f }, { delayMix, 0.35f },
                                          { reverbSize, 0.6f }, { reverbMix, 0.196f }, { gain, -13.6f }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 4.0f }, { unisonDetune, 4.5f },
                                          { chorusMode, ChorusMode::one } } },
        // Echo Pluck with the second square two octaves and a major seventh up: a glassy, chiming pluck.
        { "Echo Pluck 3", Cat::lukas, { { wave, Waveform::square }, { osc2Wave, Waveform::square }, { osc2Octave, 2.0f },
                                          { osc2Semi, 11.0f }, { osc2Detune, 10.0f }, { osc2Mix, 0.196f }, { attack, 0.001f },
                                          { decay, 0.375f }, { sustain, 0.0f }, { cutoff, 900.0f }, { resonance, 1.148f },
                                          { filterEnvAmount, 3.0f }, { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f },
                                          { filterRelease, 0.4f }, { delayFeedback, 0.55f }, { delayTone, 3500.0f }, { delayMix, 0.35f },
                                          { reverbSize, 0.6f }, { reverbMix, 0.196f }, { gain, -13.6f }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 3.0f }, { unisonDetune, 5.1f },
                                          { chorusMode, ChorusMode::one } } },
        // Echo Pluck stacked four times.
        { "Echo Pluck 4", Cat::lukas, { { wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 4.0f }, { osc2Mix, 0.3f },
                                          { attack, 0.001f }, { decay, 0.375f }, { sustain, 0.0f }, { cutoff, 900.0f }, { resonance, 1.5f },
                                          { filterEnvAmount, 3.0f }, { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f },
                                          { filterRelease, 0.4f }, { delayFeedback, 0.55f }, { delayTone, 3500.0f }, { delayMix, 0.35f },
                                          { reverbSize, 0.6f }, { reverbMix, 0.2f }, { gain, -13.6f }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 4.0f }, { unisonDetune, 4.5f } } },
        // Echo Pluck 3 held longer, brighter and with a long release, a quarter-triplet stereo echo and Chorus II.
        { "Echo Pluck Bell", Cat::lukas, { { wave, Waveform::square }, { pulseWidth, 0.448f }, { osc2Wave, Waveform::square },
                                          { osc2PulseWidth, 0.4768f }, { osc2Octave, 2.0f }, { osc2Semi, 11.0f }, { osc2Detune, 10.0f },
                                          { osc2Mix, 0.196f }, { attack, 0.001f }, { decay, 0.5935f }, { sustain, 0.532f },
                                          { release, 2.514f }, { cutoff, 1904.0f }, { resonance, 1.148f }, { filterEnvAmount, 3.0f },
                                          { filterAttack, 0.001f }, { filterDecay, 0.5293f }, { filterSustain, 0.388f },
                                          { filterRelease, 1.646f }, { chorusMix, 0.196f }, { delayMode, DelayMode::stereo },
                                          { delayFeedback, 0.55f }, { delayTone, 3500.0f }, { delayMix, 0.35f }, { reverbSize, 0.6f },
                                          { reverbMix, 0.196f }, { gain, -15.6f }, { delaySync, SyncDivision::quarterTriplet },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 4.0f },
                                          { unisonDetune, 5.9f }, { chorusMode, ChorusMode::two } } },
        // Fat Line Bass with a longer decay, a darker cutoff and some unison detune.
        { "Fat Line Bass 2", Cat::lukas, { { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.001f }, { decay, 0.6617f }, { sustain, 0.072f }, { release, 0.6237f },
                                          { cutoff, 242.7f }, { filterEnvAmount, 5.0f }, { filterAttack, 0.001f }, { filterDecay, 0.8544f },
                                          { filterSustain, 0.084f }, { filterRelease, 0.6553f }, { gain, -12.12f },
                                          { voiceMode, VoiceMode::mono }, { ampVelocity, 0.15f }, { filterSlope, FilterSlope::db24 },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.5f },
                                          { unisonVoices, 6.0f }, { unisonDetune, 5.1f }, { unisonWidth, 1.0f }, { subWave, SubWave::sine },
                                          { subMix, 0.2f }, { voiceSpread, 0.3f } } },
        // Fat Line Bass 2 with a brighter cutoff and a little more detune.
        { "Fat Line Bass 3", Cat::lukas, { { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                                          { attack, 0.001f }, { decay, 0.6617f }, { sustain, 0.072f }, { release, 0.6237f },
                                          { cutoff, 344.3f }, { filterEnvAmount, 5.0f }, { filterAttack, 0.001f }, { filterDecay, 0.8544f },
                                          { filterSustain, 0.084f }, { filterRelease, 0.6553f }, { gain, -14.04f },
                                          { voiceMode, VoiceMode::mono }, { ampVelocity, 0.15f }, { filterSlope, FilterSlope::db24 },
                                          { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.5f },
                                          { unisonVoices, 6.0f }, { unisonDetune, 6.0f }, { unisonWidth, 1.0f }, { subWave, SubWave::sine },
                                          { subMix, 0.2f }, { voiceSpread, 0.3f } } },
        // Forever Pad through the 24 dB filter, with a filter that opens at once and stays open.
        { "Forever Pad 2", Cat::lukas, { { pulseWidth, 0.6172f }, { osc2PulseWidth, 0.5308f }, { osc2Detune, 12.4f }, { osc2Mix, 0.496f },
                                          { attack, 0.152f }, { decay, 0.8f }, { sustain, 0.9f }, { release, 0.9f }, { cutoff, 440.0f },
                                          { resonance, 0.8225f }, { filterEnvAmount, 1.5f }, { filterAttack, 0.001984f },
                                          { filterDecay, 5.0f }, { filterSustain, 1.0f }, { filterRelease, 0.9828f }, { chorusRate, 0.5f },
                                          { chorusDepth, 0.6f }, { chorusMix, 0.452f }, { delayFeedback, 0.25f }, { delayTone, 3000.0f },
                                          { delayMix, 0.1f }, { reverbSize, 0.8f }, { reverbDamping, 0.4f }, { reverbMix, 0.4f },
                                          { gain, -10.7f }, { filterSlope, FilterSlope::db24 }, { filterKeyTrack, 0.512f },
                                          { unisonVoices, 4.0f }, { unisonDetune, 5.1f }, { unisonWidth, 0.0f },
                                          { chorusMode, ChorusMode::one }, { voiceSpread, 0.3f } } },
        // Forever Pad 2 with a square an octave up, five unison copies and a longer release.
        { "Forever Pad 3", Cat::lukas, { { pulseWidth, 0.6172f }, { osc2Wave, Waveform::square }, { osc2PulseWidth, 0.5308f },
                                          { osc2Octave, 1.0f }, { osc2Detune, 12.4f }, { osc2Mix, 0.204f }, { attack, 0.152f },
                                          { decay, 0.8f }, { sustain, 0.9f }, { release, 1.395f }, { cutoff, 476.4f }, { resonance, 0.8225f },
                                          { filterEnvAmount, 1.5f }, { filterAttack, 0.001984f }, { filterDecay, 5.0f },
                                          { filterSustain, 1.0f }, { filterRelease, 1.314f }, { chorusRate, 0.5f }, { chorusDepth, 0.6f },
                                          { chorusMix, 0.452f }, { delayFeedback, 0.25f }, { delayTone, 3000.0f }, { delayMix, 0.1f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.4f }, { reverbMix, 0.4f }, { gain, -10.7f },
                                          { filterSlope, FilterSlope::db24 }, { filterKeyTrack, 0.512f }, { unisonVoices, 5.0f },
                                          { unisonDetune, 7.3f }, { unisonWidth, 0.0f }, { chorusMode, ChorusMode::one },
                                          { voiceSpread, 0.3f } } },
        // Forever Pad 3 with the square a fifth higher, less chorus and more echo.
        { "Forever Pad 4", Cat::lukas, { { pulseWidth, 0.6172f }, { osc2Wave, Waveform::square }, { osc2PulseWidth, 0.5308f },
                                          { osc2Octave, 1.0f }, { osc2Semi, 7.0f }, { osc2Detune, 12.4f }, { osc2Mix, 0.296f },
                                          { attack, 0.152f }, { decay, 0.8f }, { sustain, 0.9f }, { release, 1.395f }, { cutoff, 476.4f },
                                          { resonance, 0.8225f }, { filterEnvAmount, 1.5f }, { filterAttack, 0.001984f },
                                          { filterDecay, 5.0f }, { filterSustain, 1.0f }, { filterRelease, 1.314f }, { chorusRate, 0.5f },
                                          { chorusDepth, 0.6f }, { chorusMix, 0.196f }, { delayFeedback, 0.25f }, { delayTone, 3000.0f },
                                          { delayMix, 0.196f }, { reverbSize, 0.8f }, { reverbDamping, 0.4f }, { reverbMix, 0.4f },
                                          { gain, -13.7f }, { filterSlope, FilterSlope::db24 }, { filterKeyTrack, 0.512f },
                                          { unisonVoices, 5.0f }, { unisonDetune, 7.3f }, { unisonWidth, 0.0f }, { voiceSpread, 0.3f } } },
        // Forever Pad 4 with a pulse two octaves up instead of the square, and a little more detune.
        { "Forever Pad 5", Cat::lukas, { { pulseWidth, 0.6172f }, { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.5308f },
                                          { osc2Octave, 2.0f }, { osc2Detune, 13.6f }, { osc2Mix, 0.296f }, { attack, 0.152f },
                                          { decay, 0.8f }, { sustain, 0.9f }, { release, 1.395f }, { cutoff, 476.4f }, { resonance, 0.8225f },
                                          { filterEnvAmount, 1.5f }, { filterAttack, 0.001984f }, { filterDecay, 5.0f },
                                          { filterSustain, 1.0f }, { filterRelease, 1.314f }, { chorusRate, 0.5f }, { chorusDepth, 0.6f },
                                          { chorusMix, 0.196f }, { delayFeedback, 0.25f }, { delayTone, 3000.0f }, { delayMix, 0.196f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.4f }, { reverbMix, 0.4f }, { gain, -13.2f },
                                          { filterSlope, FilterSlope::db24 }, { filterKeyTrack, 0.512f }, { unisonVoices, 5.0f },
                                          { unisonDetune, 9.1f }, { unisonWidth, 0.0f }, { voiceSpread, 0.3f } } },
        // Future Pluck with two detuned pulse waves and a darker, more resonant filter.
        { "Future Pluck 2", Cat::lukas, { { wave, Waveform::pulse }, { osc2Wave, Waveform::pulse }, { osc2Detune, 7.4f }, { osc2Mix, 0.512f },
                                          { attack, 0.001f }, { decay, 0.6f }, { sustain, 0.0f }, { cutoff, 277.0f }, { resonance, 2.136f },
                                          { filterEnvAmount, 4.0f }, { filterAttack, 0.001f }, { filterDecay, 0.35f }, { filterSustain, 0.0f },
                                          { chorusMix, 0.2f }, { delayFeedback, 0.3f }, { delayTone, 4000.0f }, { delayMix, 0.15f },
                                          { reverbSize, 0.6f }, { reverbMix, 0.06f }, { gain, -20.4f }, { filterVelocity, 0.3f },
                                          { filterSlope, FilterSlope::db24 }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 1.0f }, { unisonVoices, 6.0f },
                                          { unisonDetune, 7.6f }, { unisonWidth, 1.0f }, { unisonPhase, UnisonPhase::syncedStart },
                                          { voiceSpread, 0.196f } } },
        // A soft, bell-like Future Pluck: a triangle with another two octaves up, and a bright filter.
        { "Future Pluck 3", Cat::lukas, { { wave, Waveform::triangle }, { osc2Wave, Waveform::triangle }, { osc2Octave, 2.0f },
                                          { osc2Detune, 7.4f }, { osc2Mix, 0.496f }, { attack, 0.001f }, { decay, 0.6f }, { sustain, 0.0f },
                                          { cutoff, 6167.0f }, { resonance, 2.136f }, { filterEnvAmount, 5.0f }, { filterAttack, 0.001f },
                                          { filterDecay, 0.35f }, { filterSustain, 0.0f }, { chorusMix, 0.2f }, { delayFeedback, 0.3f },
                                          { delayTone, 4000.0f }, { delayMix, 0.15f }, { reverbSize, 0.6f }, { reverbMix, 0.06f },
                                          { gain, -12.37f }, { filterSlope, FilterSlope::db24 }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 1.0f }, { unisonVoices, 6.0f },
                                          { unisonDetune, 5.1f }, { unisonWidth, 1.0f }, { unisonPhase, UnisonPhase::syncedStart },
                                          { subWave, SubWave::sine }, { voiceSpread, 0.196f } } },
        // Two saws stacked four times with a quiet square sub-oscillator, through the 24 dB filter with a little drive.
        // Legato: overlapping notes slide without a new filter sweep.
        { "Moog Bass 2", Cat::lukas, { { osc2Detune, 0.0f }, { osc2Mix, 0.35f }, { attack, 0.002f }, { decay, 0.3f }, { release, 0.1f },
                                          { cutoff, 250.0f }, { resonance, 1.2f }, { filterEnvAmount, 3.0f }, { filterAttack, 0.001f },
                                          { filterDecay, 0.6f }, { filterRelease, 0.2f }, { chorusMix, 0.2f }, { gain, -10.0f },
                                          { voiceMode, VoiceMode::legato }, { filterDrive, 0.25f }, { filterVelocity, 0.3f },
                                          { filterSlope, FilterSlope::db24 }, { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 4.0f },
                                          { unisonDetune, 3.7f }, { subMix, 0.232f } } },
        // Moog Bass 2 with a darker cutoff and a stronger filter envelope.
        { "Moog Bass 3", Cat::lukas, { { osc2Detune, 0.0f }, { osc2Mix, 0.35f }, { attack, 0.001f }, { decay, 0.3f }, { release, 0.1f },
                                          { cutoff, 149.2f }, { resonance, 1.2f }, { filterEnvAmount, 4.16f }, { filterAttack, 0.001f },
                                          { filterDecay, 0.6f }, { filterRelease, 0.2f }, { chorusMix, 0.2f }, { gain, -10.0f },
                                          { voiceMode, VoiceMode::legato }, { filterDrive, 0.25f }, { filterVelocity, 0.3f },
                                          { filterSlope, FilterSlope::db24 }, { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 4.0f },
                                          { unisonDetune, 3.7f }, { subMix, 0.232f } } },
        // Six stacked saws that hit and fade in sixteenths (the LFO, Saw Down on Volume), with a quarter-note echo. Both
        // follow the tempo: hold a chord and let it pulse.
        { "Pulsing Saws", Cat::lukas, { { attack, 0.001f }, { decay, 5.0f }, { sustain, 1.0f }, { release, 0.001f }, { cutoff, 8232.0f },
                                          { resonance, 1.2f }, { filterAttack, 0.01515f }, { filterDecay, 5.0f }, { filterSustain, 1.0f },
                                          { filterRelease, 0.001f }, { lfoShape, LfoShape::sawDown }, { lfoTarget, LfoTarget::volume },
                                          { lfoDepth, 1.0f }, { delayFeedback, 0.3932f }, { delayMix, 0.42f }, { reverbMix, 0.1f },
                                          { gain, -15.0f }, { pitchEnvAmount, 3.0f }, { pitchEnvDecay, 0.001f },
                                          { lfoSync, SyncDivision::sixteenth }, { delaySync, SyncDivision::quarter },
                                          { filterSlope, FilterSlope::db24 }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { unisonVoices, 6.0f }, { unisonDetune, 10.6f },
                                          { unisonWidth, 0.496f } } },
        // Random Bleeps with stacked saws, a sub-oscillator and full resonance, so each random filter step rings.
        { "Random Bleeps 2", Cat::lukas, { { osc2PulseWidth, 0.7684f }, { osc2Detune, 10.6f }, { osc2Mix, 0.696f }, { attack, 0.001f },
                                          { decay, 0.3f }, { sustain, 0.9f }, { release, 0.001f }, { cutoff, 703.8f }, { resonance, 5.0f },
                                          { filterEnvAmount, 0.04f }, { filterAttack, 0.001f }, { filterRelease, 0.001f },
                                          { lfoShape, LfoShape::randomSteps }, { lfoRate, 7.861f }, { lfoDepth, 0.752f },
                                          { delayTime, 250.0f }, { delayFeedback, 0.702f }, { delayTone, 3000.0f }, { delayMix, 0.1f },
                                          { reverbSize, 0.036f }, { reverbDamping, 0.536f }, { gain, -18.08f }, { unisonVoices, 5.0f },
                                          { unisonDetune, 7.8f }, { unisonWidth, 0.204f }, { subMix, 0.296f } } },
        // The preset that the factory Synthwave Bass is based on.
        { "Synthwave Bass 2", Cat::lukas, { { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.398f },
                                          { attack, 0.001f }, { decay, 0.319f }, { sustain, 0.0f }, { release, 0.214f }, { cutoff, 339.3f },
                                          { resonance, 0.707f }, { filterEnvAmount, 5.0f }, { filterAttack, 0.001f },
                                          { filterDecay, 0.2398f }, { filterSustain, 0.0f }, { filterRelease, 0.2003f }, { chorusDepth, 0.3f },
                                          { chorusMix, 0.484f }, { delayTime, 19.81f }, { delayTone, 6108.0f }, { delayMix, 0.204f },
                                          { gain, -10.0f }, { filterDrive, 0.202f }, { filterVelocity, 0.3f },
                                          { filterSlope, FilterSlope::db24 } } },
        // A brighter Vintage Poly with four unison copies, a louder saw and more echo.
        { "Vintage Poly 2", Cat::lukas, { { wave, Waveform::pulse }, { osc2Detune, 5.0f }, { osc2Mix, 0.796f }, { attack, 0.001f },
                                          { decay, 1.0f }, { sustain, 0.7f }, { release, 0.4f }, { cutoff, 2915.0f }, { resonance, 1.2f },
                                          { filterEnvAmount, 2.0f }, { filterAttack, 0.001f }, { filterDecay, 0.8f }, { filterSustain, 0.4f },
                                          { filterRelease, 0.4f }, { chorusMix, 0.5f }, { delayMix, 0.356f }, { reverbMix, 0.104f },
                                          { gain, -11.4f }, { filterVelocity, 0.4f }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.5f }, { unisonVoices, 4.0f },
                                          { unisonDetune, 6.5f }, { unisonWidth, 0.296f }, { chorusMode, ChorusMode::one },
                                          { voiceSpread, 0.8f } } },
        // A short pulse with a saw an octave up and a light echo, for fast analog-style sequences. Play harder for more bite.
        { "Vintage Sequence", Cat::lukas, { { wave, Waveform::pulse }, { osc2Octave, 1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.704f },
                                          { attack, 0.001f }, { decay, 0.2465f }, { sustain, 0.7f }, { release, 0.2705f }, { cutoff, 601.1f },
                                          { resonance, 1.2f }, { filterEnvAmount, 4.04f }, { filterAttack, 0.001f }, { filterDecay, 0.4246f },
                                          { filterSustain, 0.4f }, { filterRelease, 0.2375f }, { delayMix, 0.2f }, { gain, -11.4f },
                                          { filterVelocity, 0.4f }, { ampEnvCurve, EnvCurve::analog }, { filterEnvCurve, EnvCurve::analog },
                                          { filterKeyTrack, 0.5f }, { unisonVoices, 3.0f }, { unisonDetune, 1.5f }, { unisonWidth, 0.296f },
                                          { voiceSpread, 0.8f } } },
        // Vintage Sequence with a wider pulse (84 %) and a little more resonance.
        { "Vintage Sequence 2", Cat::lukas, { { wave, Waveform::pulse }, { pulseWidth, 0.8368f }, { osc2Octave, 1.0f }, { osc2Detune, 5.0f },
                                          { osc2Mix, 0.704f }, { attack, 0.001f }, { decay, 0.2465f }, { sustain, 0.7f }, { release, 0.2705f },
                                          { cutoff, 624.0f }, { resonance, 1.276f }, { filterEnvAmount, 4.04f }, { filterAttack, 0.001f },
                                          { filterDecay, 0.4246f }, { filterSustain, 0.4f }, { filterRelease, 0.2375f }, { delayMix, 0.2f },
                                          { gain, -11.4f }, { filterVelocity, 0.4f }, { ampEnvCurve, EnvCurve::analog },
                                          { filterEnvCurve, EnvCurve::analog }, { filterKeyTrack, 0.5f }, { unisonVoices, 3.0f },
                                          { unisonDetune, 1.5f }, { unisonWidth, 0.296f }, { voiceSpread, 0.8f } } },

        // Added in 1.4.0: hard sync, ring modulation and FM
        // The classic sync lead: Osc 2 synced to Osc 1, and the pitch envelope sweeps only Osc 2, so the tone tears open and
        // falls back on every note. Mono with a short glide and an eighth-note echo.
        { "Sync Lead",      Cat::lead,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Sync, 1.0f }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.9f },
                                          { pitchEnvTarget, PitchEnvTarget::osc2 }, { pitchEnvAttack, 0.03f }, { pitchEnvDecay, 0.9f }, { pitchEnvAmount, 24.0f },
                                          { voiceMode, VoiceMode::mono }, { glide, 0.03f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.003f }, { decay, 0.8f }, { sustain, 0.85f }, { release, 0.2f },
                                          { cutoff, 6500.0f }, { filterDrive, 0.2f }, { filterKeyTrack, 0.4f }, { filterVelocity, 0.2f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 6.0f }, { unisonWidth, 0.5f },
                                          { delaySync, SyncDivision::eighth }, { delayFeedback, 0.3f }, { delayTone, 4000.0f }, { delayMix, 0.18f },
                                          { reverbSize, 0.5f }, { reverbMix, 0.12f },
                                          { gain, -12.0f } } },
        // A biting bass: a short sync sweep on top of each note, a sine sub for the weight, through the 24 dB filter.
        // Play harder for more bite.
        { "Sync Bass",      Cat::bass,   { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Sync, 1.0f }, { osc2Semi, 5.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.75f },
                                          { subWave, SubWave::sine }, { subMix, 0.55f },
                                          { pitchEnvTarget, PitchEnvTarget::osc2 }, { pitchEnvDecay, 0.35f }, { pitchEnvAmount, 28.0f },
                                          { voiceMode, VoiceMode::mono },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.001f }, { decay, 0.7f }, { sustain, 0.6f }, { release, 0.12f },
                                          { cutoff, 500.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.1f }, { filterDrive, 0.3f }, { filterKeyTrack, 0.4f },
                                          { filterVelocity, 0.35f }, { filterEnvAmount, 3.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.45f }, { filterSustain, 0.15f }, { filterRelease, 0.15f },
                                          { gain, -12.5f } } },
        // Two sines ring modulated: only their sum and difference sound, which don't fit a harmonic series, like a real bell.
        // Long decay and a large, bright reverb.
        { "Ring Bells",     Cat::keys,   { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 1.0f }, { osc2Semi, 8.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.75f }, { osc2Ring, 1.0f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.001f }, { decay, 4.0f }, { sustain, 0.0f }, { release, 3.0f },
                                          { ampVelocity, 0.8f }, { cutoff, 9000.0f }, { filterVelocity, 0.3f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 2.5f }, { unisonWidth, 0.8f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.3f }, { reverbMix, 0.32f },
                                          { gain, -11.0f } } },
        // The 80s digital electric piano: a sine modulated by a sine. The pitch envelope moves the FM amount, so each note
        // starts bright and softens as it rings. Chorus I for the shimmer.
        { "FM E-Piano",     Cat::keys,   { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Detune, 2.0f }, { osc2Fm, 0.2f },
                                          { pitchEnvTarget, PitchEnvTarget::fm }, { pitchEnvDecay, 0.7f }, { pitchEnvAmount, 14.0f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.001f }, { decay, 3.5f }, { sustain, 0.0f }, { release, 0.4f },
                                          { cutoff, 5000.0f }, { filterKeyTrack, 0.5f }, { filterVelocity, 0.45f },
                                          { voiceSpread, 0.15f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.45f },
                                          { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.18f },
                                          { gain, -13.0f } } },
        // A growling bass: a saw whose FM swells with every note (the pitch envelope's Attack), over a square sub.
        { "FM Growl Bass",  Cat::bass,   { { wave, Waveform::saw }, { osc2Wave, Waveform::sine }, { osc2Detune, 0.0f }, { osc2Fm, 0.25f },
                                          { subWave, SubWave::square }, { subMix, 0.35f },
                                          { pitchEnvTarget, PitchEnvTarget::fm }, { pitchEnvAttack, 0.12f }, { pitchEnvDecay, 0.6f }, { pitchEnvAmount, 22.0f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.04f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.003f }, { decay, 0.8f }, { sustain, 0.8f }, { release, 0.12f },
                                          { cutoff, 1100.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.3f }, { filterDrive, 0.4f }, { filterKeyTrack, 0.4f },
                                          { filterVelocity, 0.3f }, { filterEnvAmount, 1.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.08f }, { filterDecay, 0.6f }, { filterSustain, 0.3f }, { filterRelease, 0.15f },
                                          { gain, -14.0f } } },
        // A struck sheet of metal: ring modulation and FM between two tones that don't fit together, and a slow LFO that
        // keeps bending Osc 2, so the ringing never settles. Low notes are gongs, high notes are scrap.
        { "Metal Gong",     Cat::fx,     { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 1.0f }, { osc2Semi, 6.0f }, { osc2Detune, 31.0f }, { osc2Mix, 0.65f },
                                          { osc2Ring, 0.8f }, { osc2Fm, 0.45f },
                                          { pitchEnvTarget, PitchEnvTarget::fm }, { pitchEnvDecay, 2.5f }, { pitchEnvAmount, 14.0f },
                                          { lfoTarget, LfoTarget::osc2Pitch }, { lfoShape, LfoShape::triangle }, { lfoRate, 0.35f }, { lfoDepth, 0.03f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.001f }, { decay, 5.0f }, { sustain, 0.0f }, { release, 4.0f },
                                          { cutoff, 7000.0f }, { filterVelocity, 0.3f },
                                          { unisonVoices, 3.0f }, { unisonDetune, 7.0f }, { unisonWidth, 1.0f },
                                          { reverbSize, 0.9f }, { reverbDamping, 0.35f }, { reverbMix, 0.4f },
                                          { gain, -13.0f } } },
        // Added in 1.4.0: LFO 2, Free, Fade In, Pan and Smooth Rnd
        // A singing mono lead: play a short note and it's straight, hold it and the vibrato comes in (LFO 1, Fade In).
        // LFO 2 opens the filter a little on held notes too. Overlapping notes slide.
        { "Late Vibrato Lead", Cat::lead, { { wave, Waveform::saw }, { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.35f }, { osc2Detune, 6.0f }, { osc2Mix, 0.4f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.06f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.01f }, { decay, 0.6f }, { sustain, 0.85f }, { release, 0.25f },
                                          { cutoff, 2200.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.2f }, { filterDrive, 0.2f }, { filterKeyTrack, 0.5f },
                                          { filterVelocity, 0.2f }, { filterEnvAmount, 1.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.005f }, { filterDecay, 0.6f }, { filterSustain, 0.4f }, { filterRelease, 0.25f },
                                          { lfoTarget, LfoTarget::pitch }, { lfoRate, 5.6f }, { lfoFadeIn, 0.9f }, { lfoDepth, 0.03f },
                                          { lfo2Target, LfoTarget::cutoff }, { lfo2Rate, 5.6f }, { lfo2FadeIn, 1.2f }, { lfo2Depth, 0.08f },
                                          { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.3f }, { delayTone, 3500.0f }, { delayMix, 0.16f },
                                          { reverbSize, 0.6f }, { reverbMix, 0.18f },
                                          { gain, -14.0f } } },
        // The 70s electric piano with its stereo tremolo: the sound swings from side to side, all notes together (LFO 1 on
        // Pan, Free). A soft triangle, and a high sine that rings only at the start of each note. Play harder for more bite.
        { "Auto-Pan E-Piano", Cat::keys, { { wave, Waveform::triangle }, { osc2Wave, Waveform::sine }, { osc2Octave, 2.0f }, { osc2Semi, 7.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.22f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.002f }, { decay, 4.0f }, { sustain, 0.0f }, { release, 0.45f },
                                          { cutoff, 900.0f }, { filterDrive, 0.25f }, { filterKeyTrack, 0.7f }, { filterVelocity, 0.35f }, { filterEnvAmount, 2.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.7f }, { filterSustain, 0.0f }, { filterRelease, 0.4f },
                                          { lfoTarget, LfoTarget::pan }, { lfoRate, 3.6f }, { lfoDepth, 0.6f }, { lfoFree, 1.0f },
                                          { voiceSpread, 0.2f },
                                          { reverbSize, 0.45f }, { reverbDamping, 0.5f }, { reverbMix, 0.14f },
                                          { gain, -14.0f } } },
        // Never quite the same twice: both LFOs wander at random (Smooth Rnd, different for each note), one over the
        // filter and one across the stereo field. Hold a chord and let it move.
        { "Drifting Pad",   Cat::pad,    { { wave, Waveform::saw }, { osc2Wave, Waveform::triangle }, { osc2Octave, -1.0f }, { osc2Detune, 6.0f }, { osc2Mix, 0.4f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 9.0f }, { unisonWidth, 0.6f }, { voiceSpread, 0.4f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 1.2f }, { decay, 1.5f }, { sustain, 0.85f }, { release, 2.5f },
                                          { cutoff, 1100.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.3f }, { filterKeyTrack, 0.5f },
                                          { lfoShape, LfoShape::smoothRandom }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.45f }, { lfoDepth, 0.3f },
                                          { lfo2Shape, LfoShape::smoothRandom }, { lfo2Target, LfoTarget::pan }, { lfo2Rate, 0.35f }, { lfo2Depth, 0.7f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.4f },
                                          { reverbSize, 0.85f }, { reverbDamping, 0.5f }, { reverbMix, 0.35f },
                                          { gain, -11.0f } } },
        // Osc 2 synced to Osc 1 with LFO 1 sweeping its pitch very slowly: the harmonics glide up and down while the chord
        // stays in tune. LFO 2 moves the sound from side to side at another speed, so the two never line up.
        { "Sync Sweep Pad", Cat::pad,    { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Sync, 1.0f }, { osc2Octave, 1.0f }, { osc2Semi, 2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.7f },
                                          { unisonVoices, 3.0f }, { unisonDetune, 8.0f }, { unisonWidth, 0.8f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.7f }, { decay, 1.0f }, { sustain, 0.85f }, { release, 1.8f },
                                          { cutoff, 3200.0f }, { resonance, 0.8f }, { filterKeyTrack, 0.4f },
                                          { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::osc2Pitch }, { lfoRate, 0.13f }, { lfoDepth, 0.8f }, { lfoFree, 1.0f },
                                          { lfo2Target, LfoTarget::pan }, { lfo2Rate, 0.31f }, { lfo2Depth, 0.45f }, { lfo2Free, 1.0f },
                                          { chorusRate, 0.4f }, { chorusDepth, 0.4f }, { chorusMix, 0.3f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.45f }, { reverbMix, 0.3f },
                                          { gain, -13.0f } } },
        // Hold a chord: LFO 1 chops it into sixteenths on the song's beat (Square on Volume, Sync and Free), while LFO 2
        // opens and closes the filter over four bars. The echo fills the gaps.
        { "Trance Gate",    Cat::pad,    { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 8.0f }, { osc2Mix, 0.4f },
                                          { unisonVoices, 6.0f }, { unisonDetune, 18.0f }, { unisonWidth, 0.9f },
                                          { attack, 0.005f }, { decay, 0.5f }, { sustain, 0.9f }, { release, 0.25f },
                                          { cutoff, 2400.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.2f }, { filterKeyTrack, 0.3f },
                                          { lfoShape, LfoShape::square }, { lfoTarget, LfoTarget::volume }, { lfoSync, SyncDivision::eighth }, { lfoDepth, 1.0f }, { lfoFree, 1.0f },
                                          { lfo2Shape, LfoShape::sine }, { lfo2Target, LfoTarget::cutoff }, { lfo2Sync, SyncDivision::fourBars }, { lfo2Depth, 0.35f }, { lfo2Free, 1.0f },
                                          { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.35f }, { delayTone, 4500.0f }, { delayMix, 0.18f },
                                          { reverbSize, 0.65f }, { reverbMix, 0.2f },
                                          { gain, -12.0f } } },

        // ---- 1.5.0: arpeggiator and Drift ----

        // Hold a chord: the arpeggio of a Juno-60, pulse, saw and sub through chorus I, up over two octaves in sixteenths.
        // The pulse width moves slowly, and a little Drift keeps the steps from being identical.
        { "Juno Arp", Cat::pluck,       { { wave, Waveform::pulse }, { pulseWidth, 0.4f }, { osc2Detune, 0.0f }, { osc2Mix, 0.45f },
                                          { subMix, 0.45f },
                                          { voiceDrift, 0.2f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.002f }, { decay, 0.5f }, { sustain, 0.55f }, { release, 0.25f },
                                          { cutoff, 900.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.3f }, { filterKeyTrack, 0.5f }, { filterVelocity, 0.2f }, { filterEnvAmount, 2.3f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.35f }, { filterSustain, 0.15f }, { filterRelease, 0.25f },
                                          { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 0.5f }, { lfoDepth, 0.3f }, { lfoFree, 1.0f },
                                          { arpOn, 1.0f }, { arpRange, ArpRange::twoOctaves }, { arpGate, 0.55f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.5f },
                                          { reverbMix, 0.12f },
                                          { gain, -11.1f } } },
        // Dark synthwave: a chord runs up and down two octaves in sixteenths, with a dotted-eighth echo filling the gaps.
        // LFO 1 opens and closes the filter over four bars, in time with the song.
        { "Night Drive Arp", Cat::pluck, { { osc2Octave, -1.0f }, { osc2Detune, 9.0f }, { osc2Mix, 0.5f },
                                           { unisonVoices, 2.0f }, { unisonDetune, 8.0f }, { unisonWidth, 0.7f },
                                           { ampEnvCurve, EnvCurve::analog }, { attack, 0.002f }, { decay, 0.4f }, { sustain, 0.3f }, { release, 0.2f },
                                           { cutoff, 700.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.8f }, { filterDrive, 0.2f }, { filterKeyTrack, 0.4f }, { filterEnvAmount, 2.8f },
                                           { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.05f }, { filterRelease, 0.2f },
                                           { lfoSync, SyncDivision::fourBars }, { lfoDepth, 0.25f }, { lfoFree, 1.0f },
                                           { arpOn, 1.0f }, { arpMode, ArpMode::upDown }, { arpRange, ArpRange::twoOctaves }, { arpGate, 0.5f },
                                           { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.45f }, { delayTone, 3500.0f }, { delayMix, 0.3f },
                                           { reverbSize, 0.7f }, { reverbMix, 0.18f },
                                           { gain, -12.3f } } },
        // Hold one key: the arpeggiator jumps between the note and its octave in eighths, the Italo disco bass line.
        { "Octave Bass Arp", Cat::bass, { { osc2Wave, Waveform::square }, { osc2Detune, 4.0f }, { osc2Mix, 0.4f },
                                          { voiceMode, VoiceMode::mono },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.002f }, { decay, 0.35f }, { sustain, 0.5f }, { release, 0.06f },
                                          { cutoff, 350.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.6f }, { filterDrive, 0.3f }, { filterKeyTrack, 0.3f }, { filterEnvAmount, 3.0f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.001f }, { filterDecay, 0.2f }, { filterSustain, 0.1f }, { filterRelease, 0.08f },
                                          { arpOn, 1.0f }, { arpRange, ArpRange::twoOctaves }, { arpSync, SyncDivision::eighth },
                                          { gain, -10.1f } } },
        // Gate at 100 % ties the steps together, so with Legato and Glide they slide into each other. The resonant filter
        // opens and closes over four bars. Try three notes low on the keyboard.
        { "Acid Arp", Cat::bass,        { { voiceMode, VoiceMode::legato }, { glide, 0.05f },
                                          { attack, 0.002f }, { decay, 0.3f }, { release, 0.06f },
                                          { cutoff, 420.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 3.6f }, { filterDrive, 0.45f }, { filterEnvAmount, 2.2f },
                                          { filterDecay, 0.22f }, { filterSustain, 0.15f },
                                          { lfoShape, LfoShape::triangle }, { lfoSync, SyncDivision::fourBars }, { lfoDepth, 0.4f }, { lfoFree, 1.0f },
                                          { arpOn, 1.0f }, { arpMode, ArpMode::upDown }, { arpRange, ArpRange::twoOctaves }, { arpGate, 1.0f },
                                          { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.3f }, { delayTone, 2500.0f }, { delayMix, 0.15f },
                                          { gain, -20.7f } } },
        // Glassy FM bells (the pitch envelope gives each note a brighter start) in random order over three octaves. LFO 2 puts
        // each one somewhere else in the stereo field, with a long echo and a big reverb.
        { "Falling Stars", Cat::keys,   { { wave, Waveform::sine }, { osc2Wave, Waveform::sine }, { osc2Octave, 2.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.12f }, { osc2Fm, 0.28f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.002f }, { decay, 1.4f }, { sustain, 0.0f }, { release, 1.2f },
                                          { cutoff, 9000.0f }, { filterVelocity, 0.2f },
                                          { pitchEnvTarget, PitchEnvTarget::fm }, { pitchEnvAmount, 10.0f }, { pitchEnvDecay, 0.25f },
                                          { lfo2Shape, LfoShape::smoothRandom }, { lfo2Target, LfoTarget::pan }, { lfo2Rate, 2.5f }, { lfo2Depth, 0.6f },
                                          { arpOn, 1.0f }, { arpMode, ArpMode::randomOrder }, { arpRange, ArpRange::threeOctaves }, { arpSync, SyncDivision::eighth }, { arpGate, 0.8f },
                                          { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.5f }, { delayTone, 5000.0f }, { delayMix, 0.3f },
                                          { reverbSize, 0.85f }, { reverbDamping, 0.35f }, { reverbMix, 0.35f },
                                          { gain, -12.4f } } },
        // An old polysynth that needs a service: Drift and Spread keep the two oscillators and the voices a little out of tune
        // with each other, so no chord sounds quite the same twice.
        { "Worn Poly", Cat::keys,       { { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.35f }, { osc2Detune, 0.0f }, { osc2Mix, 0.5f },
                                          { voiceSpread, 0.25f }, { voiceDrift, 0.45f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.004f }, { decay, 1.2f }, { sustain, 0.55f }, { release, 0.35f },
                                          { cutoff, 750.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.1f }, { filterDrive, 0.15f }, { filterKeyTrack, 0.4f }, { filterVelocity, 0.3f }, { filterEnvAmount, 2.2f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.002f }, { filterDecay, 0.8f }, { filterSustain, 0.25f }, { filterRelease, 0.35f },
                                          { reverbSize, 0.45f }, { reverbMix, 0.14f },
                                          { gain, -12.3f } } },
        // Soft and dark, wavering like a worn tape: Drift nearly all the way up on two unison copies, chorus I and a dark reverb.
        { "Faded Tape Pad", Cat::pad,   { { osc2Wave, Waveform::triangle }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.45f },
                                          { unisonVoices, 2.0f }, { unisonDetune, 4.0f }, { unisonWidth, 0.8f }, { voiceSpread, 0.3f }, { voiceDrift, 0.9f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.9f }, { decay, 1.5f }, { sustain, 0.85f }, { release, 2.0f },
                                          { cutoff, 1100.0f }, { filterSlope, FilterSlope::db24 }, { filterDrive, 0.2f }, { filterKeyTrack, 0.4f }, { filterEnvAmount, 0.8f },
                                          { filterAttack, 1.2f }, { filterDecay, 2.0f }, { filterSustain, 0.5f }, { filterRelease, 2.0f },
                                          { lfoShape, LfoShape::smoothRandom }, { lfoRate, 0.3f }, { lfoDepth, 0.12f },
                                          { chorusMode, ChorusMode::one }, { chorusMix, 0.35f },
                                          { reverbSize, 0.8f }, { reverbDamping, 0.6f }, { reverbMix, 0.32f },
                                          { gain, -12.9f } } },
        // Two saws at exactly the same pitch: only Drift moves them apart, so the beating never repeats. Legato with a short glide.
        { "Two Saw Lead", Cat::lead,    { { osc2Detune, 0.0f }, { osc2Mix, 0.5f },
                                          { subMix, 0.2f },
                                          { voiceDrift, 0.7f },
                                          { voiceMode, VoiceMode::legato }, { glide, 0.06f },
                                          { ampEnvCurve, EnvCurve::analog }, { attack, 0.006f }, { decay, 0.6f }, { sustain, 0.85f }, { release, 0.25f },
                                          { cutoff, 1900.0f }, { filterSlope, FilterSlope::db24 }, { resonance, 1.3f }, { filterDrive, 0.25f }, { filterKeyTrack, 0.5f }, { filterVelocity, 0.2f }, { filterEnvAmount, 1.3f },
                                          { filterEnvCurve, EnvCurve::analog }, { filterAttack, 0.004f }, { filterDecay, 0.7f }, { filterSustain, 0.4f }, { filterRelease, 0.25f },
                                          { delaySync, SyncDivision::eighthDotted }, { delayFeedback, 0.3f }, { delayTone, 3500.0f }, { delayMix, 0.17f },
                                          { reverbSize, 0.6f }, { reverbMix, 0.16f },
                                          { gain, -15.2f } } },
    };
   #if JUCE_MSVC
    #pragma warning (pop)
   #endif

    return presets;
}
