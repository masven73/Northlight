#include "Presets/FactoryPresets.h"
#include "Parameters.h"

// Times in seconds, sustain and mix 0..1, filter env amount in octaves, gain in dB.
// Menus use the names from Parameters.h (Waveform::saw, LfoTarget::cutoff, ...).
const std::vector<FactoryPreset>& getFactoryPresets()
{
    using namespace ParamID;

    // Menu choices (Waveform::saw, ...) are stored as floats like every other value: that is intended
   #pragma warning (push)
   #pragma warning (disable: 4244)
    static const std::vector<FactoryPreset> presets
    {
        { "Init", {} },

        // Second saw slightly detuned: thicker pluck. Velocity on the filter: play harder for more snap.
        { "Plucky Bass", { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 6.0f }, { osc2Mix, 0.35f },
                           { attack, 0.002f }, { decay, 0.4f }, { sustain, 0.6f }, { release, 0.08f },
                           { cutoff, 250.0f }, { resonance, 1.8f }, { filterEnvAmount, 4.0f },
                           { filterAttack, 0.001f }, { filterDecay, 0.18f }, { filterSustain, 0.0f }, { filterRelease, 0.1f },
                           { filterVelocity, 0.5f },
                           { gain, -14.0f } } },

        // Deliberately one saw, like the classic acid bass line synth. Legato with a short glide:
        // overlapping notes slide without a new filter sweep, separate notes pluck.
        // Some drive for the squelch, and velocity on the filter as an accent: hard notes bite.
        { "Acid Bass",   { { wave, Waveform::saw },
                           { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.7f }, { release, 0.06f },
                           { cutoff, 180.0f }, { resonance, 3.8f }, { filterEnvAmount, 4.5f },
                           { filterAttack, 0.001f }, { filterDecay, 0.3f }, { filterSustain, 0.0f }, { filterRelease, 0.1f },
                           { filterDrive, 0.35f }, { filterVelocity, 0.4f },
                           { voiceMode, VoiceMode::legato }, { glide, 0.06f },
                           { gain, -18.0f } } },   // high resonance peaks loud

        // Sine + a quiet triangle an octave up, so the bass is audible on small speakers too
        { "Sub Bass",    { { wave, Waveform::sine }, { osc2Wave, Waveform::triangle }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.2f },
                           { attack, 0.005f }, { decay, 0.2f }, { sustain, 1.0f }, { release, 0.15f },
                           { cutoff, 2000.0f }, { resonance, 0.707f } } },

        // Two detuned saws, and a very slow LFO that keeps the filter gently moving. Slow, deep chorus for width. A large, soft reverb.
        { "Soft Pad",    { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 8.0f }, { osc2Mix, 0.5f },
                           { attack, 0.8f }, { decay, 1.0f }, { sustain, 0.8f }, { release, 1.5f },
                           { cutoff, 600.0f }, { resonance, 0.9f }, { filterEnvAmount, 2.0f },
                           { filterAttack, 1.5f }, { filterDecay, 2.0f }, { filterSustain, 0.5f }, { filterRelease, 1.5f },
                           { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.25f }, { lfoDepth, 0.15f },
                           { chorusRate, 0.4f }, { chorusDepth, 0.7f }, { chorusMix, 0.5f },
                           { reverbSize, 0.8f }, { reverbDamping, 0.5f }, { reverbMix, 0.43f },
                           { vibRate, 4.5f }, { gain, -15.0f } } },

        // Square with a quiet saw an octave up for extra bite; a dotted-eighth ping-pong echo (375 ms = 120 BPM).
        // Mono with a quick glide between every note, like a classic monosynth lead. A little drive for grit.
        { "Bright Lead", { { wave, Waveform::square }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 3.0f }, { osc2Mix, 0.25f },
                           { attack, 0.005f }, { decay, 0.2f }, { sustain, 0.9f }, { release, 0.2f },
                           { cutoff, 2500.0f }, { resonance, 1.2f }, { filterEnvAmount, 1.5f },
                           { filterAttack, 0.001f }, { filterDecay, 0.4f }, { filterSustain, 0.4f }, { filterRelease, 0.2f },
                           { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.35f }, { delayTone, 4000.0f }, { delayMix, 0.25f },
                           { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.15f },
                           { filterDrive, 0.25f },
                           { voiceMode, VoiceMode::mono }, { glide, 0.04f },
                           { vibRate, 5.5f }, { gain, -14.0f } } },

        // Filter sweeps down; a square an octave below keeps body as it closes
        { "Downsweep",   { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.3f },
                           { attack, 0.005f }, { decay, 1.5f }, { sustain, 0.5f }, { release, 0.4f },
                           { cutoff, 4000.0f }, { resonance, 2.5f }, { filterEnvAmount, -3.0f },
                           { filterAttack, 0.001f }, { filterDecay, 1.5f }, { filterSustain, 0.0f }, { filterRelease, 0.4f } } },

        // Triangle on its own: soft and hollow. Push the mod wheel up for vibrato. Played in a small hall.
        // Legato, like a real flute: overlapping notes are slurred (no new attack).
        // (Breathy Flute further down is the two-oscillator version.)
        { "Flute",       { { wave, Waveform::triangle },
                           { attack, 0.08f }, { decay, 0.3f }, { sustain, 0.85f }, { release, 0.25f },
                           { cutoff, 3000.0f }, { resonance, 0.707f }, { vibRate, 5.0f },
                           { reverbSize, 0.6f }, { reverbDamping, 0.6f }, { reverbMix, 0.28f },
                           { voiceMode, VoiceMode::legato } } },

        // Narrow pulse: thin, nasal, 8-bit style. A slow LFO nudges the width for a little movement.
        // A short bright ping-pong echo, like the echo trick of old game music. Mono without glide:
        // one note per channel, as on the old sound chips.
        { "Chip Lead",   { { wave, Waveform::pulse }, { pulseWidth, 0.125f },
                           { attack, 0.002f }, { decay, 0.1f }, { sustain, 0.8f }, { release, 0.05f },
                           { cutoff, 12000.0f }, { resonance, 0.707f },
                           { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 0.4f }, { lfoDepth, 0.2f },
                           { delayMode, DelayMode::pingPong }, { delayTime, 150.0f }, { delayFeedback, 0.4f }, { delayTone, 8000.0f }, { delayMix, 0.25f },
                           { voiceMode, VoiceMode::mono },
                           { gain, -18.0f } } },

        // Noise: short burst, no pitch
        { "Shaker",      { { wave, Waveform::noise },
                           { attack, 0.001f }, { decay, 0.09f }, { sustain, 0.0f }, { release, 0.07f },
                           { cutoff, 7000.0f }, { resonance, 0.8f } } },

        // Noise through a slowly opening resonant filter; a slow LFO adds gusts; a big, dark reverb makes it a wide open space
        { "Wind Sweep",  { { wave, Waveform::noise },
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
        { "Supersaw Lead",  { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Detune, 12.0f }, { osc2Mix, 0.5f },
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
        { "Fat Bass",       { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 5.0f }, { osc2Mix, 0.45f },
                              { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.8f }, { release, 0.08f },
                              { cutoff, 300.0f }, { resonance, 1.5f }, { filterEnvAmount, 3.5f },
                              { filterAttack, 0.001f }, { filterDecay, 0.25f }, { filterSustain, 0.1f }, { filterRelease, 0.1f },
                              { filterVelocity, 0.4f },
                              { voiceMode, VoiceMode::mono } } },

        // Osc 2 a fifth up (7 semitones): every key plays a power chord. Slow LFO breathes the filter,
        // a gentle chorus widens it. Long, bright reverb.
        { "Fifths Pad",     { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Semi, 7.0f }, { osc2Detune, 4.0f }, { osc2Mix, 0.5f },
                              { attack, 0.6f }, { decay, 1.0f }, { sustain, 0.8f }, { release, 1.5f },
                              { cutoff, 700.0f }, { resonance, 0.9f }, { filterEnvAmount, 2.0f },
                              { filterAttack, 1.2f }, { filterDecay, 2.0f }, { filterSustain, 0.5f }, { filterRelease, 1.5f },
                              { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.15f }, { lfoDepth, 0.2f },
                              { chorusRate, 0.5f }, { chorusDepth, 0.5f }, { chorusMix, 0.4f },
                              { reverbSize, 0.85f }, { reverbDamping, 0.4f }, { reverbMix, 0.47f },
                              { gain, -15.0f } } },

        // A little noise under a triangle sounds like breath; a slightly bigger room than Flute.
        // Legato with a touch of glide: slurred notes bend into each other, like a flute played expressively.
        { "Breathy Flute",  { { wave, Waveform::triangle }, { osc2Wave, Waveform::noise }, { osc2Mix, 0.15f },
                              { attack, 0.08f }, { decay, 0.3f }, { sustain, 0.85f }, { release, 0.25f },
                              { cutoff, 3500.0f }, { resonance, 0.707f }, { vibRate, 5.0f },
                              { reverbSize, 0.7f }, { reverbDamping, 0.6f }, { reverbMix, 0.37f },
                              { voiceMode, VoiceMode::legato }, { glide, 0.04f } } },

        // Sine plus a square an octave up, no filter movement: simple organ
        // (Tremolo Organ further down adds an LFO on volume)
        { "Organ",          { { wave, Waveform::sine }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                              { attack, 0.005f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.08f },
                              { cutoff, 4000.0f }, { resonance, 0.707f }, { gain, -14.0f } } },

        // Narrow pulse (thin, reedy) + wider detuned pulse (fuller): the two drift
        // against each other. Fixed widths on purpose: PWM Strings is the LFO-swept version.
        // Chorus at about half mix: the classic 80s polysynth pad. Medium reverb.
        { "Pulse Pad",      { { wave, Waveform::pulse }, { pulseWidth, 0.15f },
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
        { "Wobble Bass",    { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.4f },
                              { attack, 0.002f }, { decay, 0.3f }, { sustain, 1.0f }, { release, 0.1f },
                              { cutoff, 220.0f }, { resonance, 2.5f }, { filterDrive, 0.4f },
                              { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 3.0f }, { lfoDepth, 0.8f },
                              { voiceMode, VoiceMode::legato }, { glide, 0.08f },
                              { gain, -14.0f } } },

        // LFO on volume: organ with a rotary-speaker-like tremolo
        { "Tremolo Organ",  { { wave, Waveform::sine }, { osc2Wave, Waveform::square }, { osc2Octave, 1.0f }, { osc2Detune, 0.0f }, { osc2Mix, 0.35f },
                              { attack, 0.005f }, { decay, 0.1f }, { sustain, 1.0f }, { release, 0.08f },
                              { cutoff, 4000.0f }, { resonance, 0.707f },
                              { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::volume }, { lfoRate, 6.0f }, { lfoDepth, 0.5f },
                              { gain, -14.0f } } },

        // LFO sweeps both pulse widths slowly: the classic PWM string pad. The chorus runs at a
        // different speed from the LFO, so the two movements don't line up. Reverb like a string section in a hall.
        { "PWM Strings",    { { wave, Waveform::pulse }, { pulseWidth, 0.5f },
                              { osc2Wave, Waveform::pulse }, { osc2PulseWidth, 0.5f }, { osc2Detune, 6.0f }, { osc2Mix, 0.5f },
                              { attack, 0.5f }, { decay, 1.0f }, { sustain, 0.85f }, { release, 1.2f },
                              { cutoff, 2500.0f }, { resonance, 0.8f },
                              { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::pulseWidth }, { lfoRate, 0.6f }, { lfoDepth, 0.8f },
                              { chorusRate, 0.45f }, { chorusDepth, 0.5f }, { chorusMix, 0.45f },
                              { reverbSize, 0.7f }, { reverbDamping, 0.5f }, { reverbMix, 0.31f },
                              { gain, -14.0f } } },

        // Random LFO on a resonant filter: a new filter step every cycle (sample & hold).
        // A dark eighth-note ping-pong echo (250 ms) scatters the bleeps across the stereo field.
        { "Random Bleeps",  { { wave, Waveform::saw },
                              { attack, 0.002f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.2f },
                              { cutoff, 900.0f }, { resonance, 3.0f },
                              { lfoShape, LfoShape::random }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 8.0f }, { lfoDepth, 0.6f },
                              { delayMode, DelayMode::pingPong }, { delayTime, 250.0f }, { delayFeedback, 0.45f }, { delayTone, 3000.0f }, { delayMix, 0.3f },
                              { gain, -18.0f } } },

        // Added after 1.0.0 (new presets go at the end, so the DAW's program numbers stay the same)

        // High-pass filter: two saws an octave apart with all the low end taken out, so it floats above
        // a bass line. A very slow LFO breathes the cutoff; chorus and a big soft reverb add the air.
        { "Airy Pad",       { { wave, Waveform::saw }, { osc2Wave, Waveform::saw }, { osc2Octave, 1.0f }, { osc2Detune, 6.0f }, { osc2Mix, 0.4f },
                              { attack, 1.2f }, { decay, 1.0f }, { sustain, 0.9f }, { release, 2.0f },
                              { filterType, FilterType::highPass }, { cutoff, 600.0f }, { resonance, 1.2f },
                              { lfoShape, LfoShape::triangle }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.12f }, { lfoDepth, 0.25f },
                              { chorusRate, 0.3f }, { chorusDepth, 0.6f }, { chorusMix, 0.5f },
                              { reverbSize, 0.85f }, { reverbDamping, 0.3f }, { reverbMix, 0.5f },
                              { gain, -12.0f } } },

        // Band-pass filter with high resonance: a vowel-like peak, and a slow LFO moves it like a mouth
        // opening and closing. Driven a little, velocity opens the filter, legato with a short glide.
        { "Vocal Lead",     { { wave, Waveform::saw }, { osc2Wave, Waveform::square }, { osc2Detune, 5.0f }, { osc2Mix, 0.3f },
                              { attack, 0.02f }, { decay, 0.3f }, { sustain, 0.9f }, { release, 0.25f },
                              { filterType, FilterType::bandPass }, { cutoff, 900.0f }, { resonance, 3.0f },
                              { filterDrive, 0.3f }, { filterVelocity, 0.3f },
                              { lfoShape, LfoShape::sine }, { lfoTarget, LfoTarget::cutoff }, { lfoRate, 0.5f }, { lfoDepth, 0.25f },
                              { delayMode, DelayMode::pingPong }, { delayTime, 375.0f }, { delayFeedback, 0.3f }, { delayTone, 4000.0f }, { delayMix, 0.2f },
                              { reverbSize, 0.5f }, { reverbDamping, 0.5f }, { reverbMix, 0.2f },
                              { voiceMode, VoiceMode::legato }, { glide, 0.07f },
                              { vibRate, 5.5f }, { gain, -16.0f } } },   // the resonant band-pass peak is loud
    };
   #pragma warning (pop)

    return presets;
}
