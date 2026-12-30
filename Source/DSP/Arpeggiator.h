#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Parameters.h"

//==============================================================================
// Plays the held keys one at a time, in steps. It sits between the incoming MIDI and the synth: process() takes a
// block's MIDI and returns what the synth should play. Off, that is the incoming MIDI itself, untouched.
//
// The steps follow the Rate knob, or a note length (Sync). With Sync on and the host playing they are locked to the
// song position; otherwise they start with the first key. Hold (and the sustain pedal, which doesn't reach the synth
// while the arpeggiator is on) keeps the keys after they are let go, until new ones are played.
class Arpeggiator
{
public:
    explicit Arpeggiator (juce::AudioProcessorValueTreeState& state);

    void prepare (double newSampleRate);   // also forgets all keys

    // songPosition: at the start of the block, in quarter notes; empty unless the host is playing.
    // The result is valid until the next call.
    const juce::MidiBuffer& process (const juce::MidiBuffer& midi, int numSamples, double bpm,
                                     juce::Optional<double> songPosition);

private:
    static constexpr int numNotes = 128;

    void trackWhileOff (const juce::MidiBuffer& midi);
    void turnOn();
    void turnOff();
    void handleEvent (const juce::MidiMessageMetadata&, int sample);
    void keyDown (int note, int velocity);
    void keyUp (int note);
    void clearKeys();
    void releaseLatchedKeys();
    bool isLatching() const noexcept { return hold || pedalDown; }

    void updateClock (double bpm, juce::Optional<double> songPosition);
    void advance (int sample);
    void playStep (int sample, double stepsLate);
    void stopNote (int sample);

    struct PatternNote { int note, velocity; };
    PatternNote getNextNote();

    // A key that comes this much of a step after the beat is played at once, instead of waiting for the next step
    static constexpr double maxLateStart = 0.25;

    // After a jump in the song, a step isn't played again if one was played this recently (in steps)
    static constexpr double shortestRepeat = 0.1;

    // The song position moved by more than this many steps since the last block: a jump (loop, or play pressed)
    static constexpr double jumpThreshold = 0.02;

    // Rounding errors in the position (in steps) don't make a step a sample late
    static constexpr double rounding = 1.0e-6;

    // Room for the MIDI events of one block, so that the audio thread never allocates
    static constexpr int midiBytesReserved = 16384;

    std::atomic<float>* const onParam;
    std::atomic<float>* const holdParam;
    std::atomic<float>* const modeParam;
    std::atomic<float>* const rangeParam;
    std::atomic<float>* const syncParam;
    std::atomic<float>* const rateParam;
    std::atomic<float>* const gateParam;

    double sampleRate = 44100.0;
    juce::MidiBuffer output;

    // The switches and knobs in this block
    bool   isOn = false, hold = false;
    int    mode = ArpMode::up, octaves = 1;
    double gate = 0.5;             // note length, in steps; 1: each note lasts until the next one starts

    // Keys: down = pressed right now; held = played by the arpeggiator (also when latched by Hold or the pedal)
    struct Key
    {
        bool down = false, held = false;
        int  velocity = 0;
    };

    std::array<Key, numNotes> keys;
    int  numDown = 0, numHeld = 0;
    bool pedalDown = false;
    int  channel   = 1;            // of the last key
    int  pedalChannel = 1;

    // Steps: a new one starts when position passes a whole number
    double position  = 0.0;
    double increment = 0.0;        // steps per sample
    double lastStep  = 0.0;        // the last step played or skipped (a whole number)
    double stepsSinceLast = 1.0;   // how long ago a step was played, in steps
    bool   followsSong = false, songWasPlaying = false;
    bool   startPending = false;   // the first key was pressed: start as soon as possible

    int patternIndex   = 0;        // where in the pattern the next step is
    int soundingNote   = -1;       // -1: none
    int soundingChannel = 1;
    int samplesToStop  = 0;        // until the sounding note ends; 0: it lasts until the next one
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Arpeggiator)
};
