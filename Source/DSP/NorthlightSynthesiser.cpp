#include "DSP/NorthlightSynthesiser.h"
#include "Parameters.h"

NorthlightSynthesiser::NorthlightSynthesiser (juce::AudioProcessorValueTreeState& state)
    : voiceMode (getRawParameter (state, ParamID::voiceMode)),
      lfoClocks {{ { state, ParamID::lfoRate,  ParamID::lfoSync },
                   { state, ParamID::lfo2Rate, ParamID::lfo2Sync } }}
{
}

void NorthlightSynthesiser::updateLfoClocks (double bpm, juce::Optional<double> songPosition) noexcept
{
    for (auto& clock : lfoClocks)
        clock.startBlock (getSampleRate(), bpm, songPosition);
}

// Called for each stretch between two MIDI events, also when no note plays: the clocks always run, and a note
// starting inside the block finds them at its own time
void NorthlightSynthesiser::renderVoices (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    juce::Synthesiser::renderVoices (output, startSample, numSamples);

    for (auto& clock : lfoClocks)
        clock.advance (numSamples);
}

void NorthlightSynthesiser::noteOn (int midiChannel, int midiNoteNumber, float velocity)
{
    const juce::ScopedLock sl (lock);
    applyVoiceModeChange();

    if (activeMode == VoiceMode::poly)
    {
        juce::Synthesiser::noteOn (midiChannel, midiNoteNumber, velocity);
        return;
    }

    removeHeldNotes (midiChannel, midiNoteNumber);   // in case the same key arrives twice
    const bool otherKeyHeld = numHeldNotes > 0;

    if (numHeldNotes == (int) heldNotes.size())      // full (only with many channels): forget the oldest
        removeHeldNotes (heldNotes[0].channel, heldNotes[0].note);

    heldNotes[(size_t) numHeldNotes++] = { midiChannel, midiNoteNumber, velocity };

    auto* voice = getMonoVoice();
    if (voice == nullptr)
        return;

    SynthVoice::NoteStart start;
    start.continueSound = voice->isVoiceActive();   // carry on from where the sound is (no click)

    if (activeMode == VoiceMode::legato)
    {
        start.retrigger = ! otherKeyHeld;   // overlapping notes: no new attack...
        start.glide     = otherKeyHeld;     // ...and only they glide
    }

    playMonoNote (heldNotes[(size_t) numHeldNotes - 1], start);
}

void NorthlightSynthesiser::noteOff (int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff)
{
    const juce::ScopedLock sl (lock);
    applyVoiceModeChange();

    if (activeMode == VoiceMode::poly)
    {
        juce::Synthesiser::noteOff (midiChannel, midiNoteNumber, velocity, allowTailOff);
        return;
    }

    removeHeldNotes (midiChannel, midiNoteNumber);

    auto* voice = getMonoVoice();
    if (voice == nullptr || voice->getCurrentlyPlayingNote() != midiNoteNumber || ! voice->isPlayingChannel (midiChannel))
        return;   // a key a newer note had taken over from: nothing to hear

    if (numHeldNotes > 0)
    {
        // Back to the newest key still held: a legato step in Legato, a new attack in Mono
        SynthVoice::NoteStart start;
        start.continueSound = true;
        start.retrigger     = activeMode == VoiceMode::mono;
        playMonoNote (heldNotes[(size_t) numHeldNotes - 1], start);
    }
    else
    {
        juce::Synthesiser::noteOff (midiChannel, midiNoteNumber, velocity, allowTailOff);   // also handles the sustain pedal
    }
}

void NorthlightSynthesiser::allNotesOff (int midiChannel, bool allowTailOff)
{
    const juce::ScopedLock sl (lock);
    removeHeldNotes (midiChannel, -1);
    juce::Synthesiser::allNotesOff (midiChannel, allowTailOff);
}

void NorthlightSynthesiser::handleController (int midiChannel, int controllerNumber, int controllerValue)
{
    if (controllerNumber == 1)          // mod wheel
        modWheel = (float) controllerValue / 127.0f;
    else if (controllerNumber == 121)   // reset all controllers
        modWheel = 0.0f;

    juce::Synthesiser::handleController (midiChannel, controllerNumber, controllerValue);
}

//==============================================================================
// The mode only changes between notes: notes still sounding are released, so none hang
// (a Poly note's key-up would otherwise arrive in Mono mode, or the other way round).
void NorthlightSynthesiser::applyVoiceModeChange()
{
    const int mode = (int) voiceMode->load();
    if (mode == activeMode)
        return;

    // Not allNotesOff(): that would also forget a sustain pedal that's held down
    for (auto* voice : voices)
        if (voice->isVoiceActive())
            stopVoice (voice, 1.0f, true);

    numHeldNotes = 0;
    activeMode   = mode;
}

void NorthlightSynthesiser::removeHeldNotes (int midiChannel, int midiNoteNumber)
{
    int kept = 0;
    for (int i = 0; i < numHeldNotes; ++i)
    {
        const auto& held = heldNotes[(size_t) i];
        const bool matches = (midiChannel <= 0 || held.channel == midiChannel)
                          && (midiNoteNumber < 0 || held.note == midiNoteNumber);
        if (! matches)
            heldNotes[(size_t) kept++] = held;
    }
    numHeldNotes = kept;
}

void NorthlightSynthesiser::playMonoNote (const HeldNote& held, SynthVoice::NoteStart start)
{
    auto* voice = getMonoVoice();
    auto  sound = getSound (0);
    if (voice == nullptr || sound == nullptr)
        return;

    // startVoice() records the note for the base class (so key-ups and the sustain pedal find it),
    // then calls the voice's startNote(), which reads 'start'
    voice->setNextNoteStart (start);
    startVoice (voice, sound.get(), held.channel, held.note, held.velocity);
}

SynthVoice* NorthlightSynthesiser::getMonoVoice() const
{
    return getNumVoices() > 0 ? dynamic_cast<SynthVoice*> (getVoice (0)) : nullptr;
}
