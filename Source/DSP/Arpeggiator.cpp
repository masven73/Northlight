#include "DSP/Arpeggiator.h"

Arpeggiator::Arpeggiator (juce::AudioProcessorValueTreeState& state)
    : onParam    (getRawParameter (state, ParamID::arpOn)),
      holdParam  (getRawParameter (state, ParamID::arpHold)),
      modeParam  (getRawParameter (state, ParamID::arpMode)),
      rangeParam (getRawParameter (state, ParamID::arpRange)),
      syncParam  (getRawParameter (state, ParamID::arpSync)),
      rateParam  (getRawParameter (state, ParamID::arpRate)),
      gateParam  (getRawParameter (state, ParamID::arpGate))
{
}

void Arpeggiator::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    output.ensureSize (midiBytesReserved);
    output.clear();

    clearKeys();
    pedalDown      = false;
    isOn           = false;   // switches on in the first block, if it should be
    followsSong    = false;
    songWasPlaying = false;
    stepsSinceLast = 1.0;
    soundingNote   = -1;
    samplesToStop  = 0;
}

const juce::MidiBuffer& Arpeggiator::process (const juce::MidiBuffer& midi, int numSamples, double bpm,
                                              juce::Optional<double> songPosition)
{
    const bool shouldBeOn = onParam->load() > 0.5f;

    if (! shouldBeOn && ! isOn)
    {
        trackWhileOff (midi);
        songWasPlaying = songPosition.hasValue();
        return midi;
    }

    output.clear();
    const bool newHold = holdParam->load() > 0.5f;

    if (! shouldBeOn)   // just switched off
    {
        turnOff();
        trackWhileOff (midi);
        output.addEvents (midi, 0, -1, 0);
        songWasPlaying = songPosition.hasValue();
        return output;
    }

    if (! isOn)
        turnOn();

    if (hold && ! newHold && ! pedalDown)
        releaseLatchedKeys();

    hold    = newHold;
    mode    = (int) modeParam->load();
    octaves = (int) rangeParam->load() + 1;
    gate    = gateParam->load();

    // When the song stops, so do the keys that Hold kept
    if (songWasPlaying && ! songPosition.hasValue())
        releaseLatchedKeys();
    songWasPlaying = songPosition.hasValue();

    updateClock (bpm, songPosition);

    // All events at a sample come before the step there, so a chord that starts on the beat is complete for its first step
    auto event = midi.begin();
    for (int i = 0; i < numSamples; ++i)
    {
        for (; event != midi.end() && (*event).samplePosition <= i; ++event)
            handleEvent (*event, i);

        advance (i);
    }

    return output;
}

//==============================================================================
// Off: the MIDI goes straight to the synth, and only the keys and the pedal are remembered, for when it is switched on
void Arpeggiator::trackWhileOff (const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        if (metadata.numBytes > 3)   // system exclusive: nothing for the arpeggiator (and it would need memory)
            continue;

        const auto message = metadata.getMessage();
        if (message.isNoteOn())
        {
            channel = message.getChannel();
            keyDown (message.getNoteNumber(), message.getVelocity());
        }
        else if (message.isNoteOff())
        {
            keyUp (message.getNoteNumber());
        }
        else if (message.isSustainPedalOn() || message.isSustainPedalOff())
        {
            pedalDown    = message.isSustainPedalOn();
            pedalChannel = message.getChannel();
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            clearKeys();
        }
    }
}

// The arpeggiator takes over the keys that are down: the synth lets go of them (and of its sustain pedal)
void Arpeggiator::turnOn()
{
    isOn = true;

    for (int ch = 1; ch <= 16; ++ch)
        output.addEvent (juce::MidiMessage::allNotesOff (ch), 0);

    numHeld = 0;
    for (auto& key : keys)
    {
        key.held = key.down;
        if (key.down)
            ++numHeld;
    }

    patternIndex = 0;
    startPending = numHeld > 0;
}

// Keys that are still down stay silent until they are pressed again
void Arpeggiator::turnOff()
{
    stopNote (0);
    isOn = false;
    startPending = false;

    if (pedalDown)
        output.addEvent (juce::MidiMessage::controllerEvent (pedalChannel, 64, 127), 0);
}

void Arpeggiator::handleEvent (const juce::MidiMessageMetadata& metadata, int sample)
{
    if (metadata.numBytes > 3)   // system exclusive: nothing for the synth
        return;

    const auto message = metadata.getMessage();

    if (message.isNoteOn())
    {
        channel = message.getChannel();
        keyDown (message.getNoteNumber(), message.getVelocity());
    }
    else if (message.isNoteOff())
    {
        keyUp (message.getNoteNumber());
    }
    else if (message.isSustainPedalOn() || message.isSustainPedalOff())
    {
        pedalDown    = message.isSustainPedalOn();
        pedalChannel = message.getChannel();
        if (! isLatching())
            releaseLatchedKeys();
    }
    else
    {
        if (message.isAllNotesOff() || message.isAllSoundOff())
            clearKeys();

        output.addEvent (message, sample);   // wheels, controllers, ...: on to the synth
    }
}

//==============================================================================
void Arpeggiator::keyDown (int note, int velocity)
{
    // All keys had been let go: the new ones replace those that were latched, and the steps go on in the same rhythm
    const bool replacesLatched = numDown == 0 && numHeld > 0;
    if (replacesLatched)
        releaseLatchedKeys();

    auto& key = keys[(size_t) note];
    key.velocity = velocity;

    if (! key.down)
    {
        key.down = true;
        ++numDown;
    }

    if (! key.held)
    {
        key.held = true;
        if (++numHeld == 1)   // the first key: the pattern starts from its beginning
        {
            patternIndex = 0;
            startPending = startPending || ! replacesLatched;
        }
    }
}

void Arpeggiator::keyUp (int note)
{
    auto& key = keys[(size_t) note];
    if (key.down)
    {
        key.down = false;
        --numDown;
    }

    if (key.held && ! (isOn && isLatching()))
    {
        key.held = false;
        --numHeld;
    }
}

void Arpeggiator::releaseLatchedKeys()
{
    for (auto& key : keys)
    {
        if (key.held && ! key.down)
        {
            key.held = false;
            --numHeld;
        }
    }
}

void Arpeggiator::clearKeys()
{
    keys.fill ({});
    numDown = numHeld = 0;
    startPending = false;
}

//==============================================================================
void Arpeggiator::updateClock (double bpm, juce::Optional<double> songPosition)
{
    const int  division = (int) syncParam->load();
    const bool synced   = division != SyncDivision::off;
    increment = (synced ? SyncDivision::getHz (division, bpm) : (double) rateParam->load()) / sampleRate;

    const bool wasFollowing = followsSong;
    followsSong = synced && songPosition.hasValue();

    if (followsSong)
    {
        // Tiny corrections just move the position. After a jump, the steps go on from the new place in the song.
        const double newPosition = *songPosition / SyncDivision::getBeats (division);
        const bool   jumped      = ! wasFollowing || std::abs (newPosition - position) > jumpThreshold;
        position = newPosition;

        if (jumped)
        {
            // Right on a step: that one is still to be played (unless it just was, at the end of a loop)
            lastStep = std::floor (position);
            if (position - lastStep < 2.0 * increment && stepsSinceLast > shortestRepeat)
                lastStep -= 1.0;
        }
    }
}

// One sample: ends the sounding note when its time is up, and plays a step when it's time for one
void Arpeggiator::advance (int sample)
{
    if (samplesToStop > 0 && --samplesToStop == 0)
        stopNote (sample);

    if (numHeld == 0)
    {
        stopNote (sample);   // no keys left: silent at once
        startPending = false;
        lastStep = std::floor (position);
    }
    else if (startPending)
    {
        startPending = false;

        if (! followsSong)
        {
            position = lastStep = 0.0;   // the steps count from the first key
            playStep (sample, 0.0);
        }
        else
        {
            // In the song: on the beat. A key that comes just after it (played by hand) isn't kept waiting.
            const double late = position - std::floor (position);
            if (late < maxLateStart)
            {
                lastStep = std::floor (position);
                playStep (sample, late);
            }
            else
            {
                stopNote (sample);
            }
        }
    }
    else if (position + rounding >= lastStep + 1.0)
    {
        lastStep = std::floor (position + rounding);
        playStep (sample, 0.0);
    }

    position       += increment;
    stepsSinceLast += increment;
}

void Arpeggiator::playStep (int sample, double stepsLate)
{
    const auto [note, velocity] = getNextNote();
    const bool tied = gate >= 1.0 && note != soundingNote;

    // Tied notes overlap, so that Mono and Legato (and Glide) play them as one line
    const int previous = soundingNote, previousChannel = soundingChannel;
    if (! tied)
        stopNote (sample);

    output.addEvent (juce::MidiMessage::noteOn (channel, note, (juce::uint8) velocity), sample);

    if (tied && previous >= 0)
        output.addEvent (juce::MidiMessage::noteOff (previousChannel, previous), sample);

    soundingNote    = note;
    soundingChannel = channel;
    stepsSinceLast  = 0.0;
    samplesToStop   = gate >= 1.0 ? 0 : juce::jmax (1, juce::roundToInt (juce::jmin (gate, 1.0 - stepsLate) / increment));
}

void Arpeggiator::stopNote (int sample)
{
    if (soundingNote >= 0)
        output.addEvent (juce::MidiMessage::noteOff (soundingChannel, soundingNote), sample);

    soundingNote  = -1;
    samplesToStop = 0;
}

// The next note of the pattern: the held keys from low to high, repeated an octave higher for each octave of Range
Arpeggiator::PatternNote Arpeggiator::getNextNote()
{
    const int total = numHeld * octaves;
    int index = 0;

    switch (mode)
    {
        case ArpMode::up:
            index = patternIndex % total;
            patternIndex = index + 1;
            break;

        case ArpMode::down:
            patternIndex %= total;
            index = total - 1 - patternIndex;
            ++patternIndex;
            break;

        case ArpMode::upDown:   // the top and bottom notes are played once
        {
            const int length = juce::jmax (1, 2 * total - 2);
            patternIndex %= length;
            index = patternIndex < total ? patternIndex : length - patternIndex;
            ++patternIndex;
            break;
        }

        default:   // random: never the same place twice in a row
            index = total > 1 ? (patternIndex + 1 + random.nextInt (total - 1)) % total : 0;
            patternIndex = index;
            break;
    }

    int remaining = index % numHeld, note = 0;   // numHeld is at least 1 here
    while (! keys[(size_t) note].held || remaining-- > 0)
        ++note;

    const int velocity = keys[(size_t) note].velocity;
    note += 12 * (index / numHeld);
    while (note >= numNotes)   // above the MIDI range: an octave lower
        note -= 12;

    return { note, velocity };
}
