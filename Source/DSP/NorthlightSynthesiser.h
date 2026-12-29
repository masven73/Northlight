#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Parameters.h"
#include "DSP/SynthVoice.h"

//==============================================================================
// juce::Synthesiser plus three things the base class doesn't do:
//
// The mod wheel position, shared by all voices. JUCE only forwards controller messages to
// voices that are already playing, so a note started after the wheel moved would miss it.
//
// The LFOs' speeds and free-running positions (LfoClock), also shared by all voices.
//
// The voice modes (VoiceMode in Parameters.h):
//   Poly   : JUCE's normal note handling over all voices.
//   Mono   : one voice. The newest held key sounds; letting it go returns to the key held
//            before it (a note stack). Every note restarts the envelopes.
//   Legato : as Mono, but a note played while another key is held only changes the pitch
//            (no new attack) and glides. A detached note restarts the envelopes and doesn't glide.
// Glide itself (sliding from the voice's previous note) is done by SynthVoice.
//
// Everything here runs on the audio thread: the note stack is a fixed array, nothing allocates.
class NorthlightSynthesiser : public juce::Synthesiser
{
public:
    explicit NorthlightSynthesiser (juce::AudioProcessorValueTreeState& state);

    const float& getModWheel() const noexcept { return modWheel; }

    // Called by the processor at the start of every block, with the host's tempo in BPM and, while it plays, the song
    // position in quarter notes
    void updateLfoClocks (double bpm, juce::Optional<double> songPosition) noexcept;
    const VoiceModulation::LfoClocks& getLfoClocks() const noexcept { return lfoClocks; }

    void noteOn (int midiChannel, int midiNoteNumber, float velocity) override;
    void noteOff (int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff) override;
    void allNotesOff (int midiChannel, bool allowTailOff) override;
    void handleController (int midiChannel, int controllerNumber, int controllerValue) override;

protected:
    void renderVoices (juce::AudioBuffer<float>& output, int startSample, int numSamples) override;
    using juce::Synthesiser::renderVoices;   // keeps the double-precision version visible (never used)

private:
    struct HeldNote
    {
        int   channel  = 1;
        int   note     = 0;
        float velocity = 0.0f;
    };

    void applyVoiceModeChange();
    void removeHeldNotes (int midiChannel, int midiNoteNumber);   // channel <= 0: any channel, note < 0: any note
    void playMonoNote (const HeldNote&, SynthVoice::NoteStart);
    SynthVoice* getMonoVoice() const;

    std::atomic<float>* voiceMode = nullptr;
    int activeMode = VoiceMode::poly;   // the mode the held notes were played in

    std::array<HeldNote, 128> heldNotes {};   // keys held in Mono/Legato, oldest first
    int numHeldNotes = 0;

    float modWheel = 0.0f;   // 0..1
    VoiceModulation::LfoClocks lfoClocks;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightSynthesiser)
};
