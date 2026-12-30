// Renders a MIDI file through Northlight to a WAV file, for listening to and analysing a preset
// (e.g. next to a recording of another synth playing the same file).
//
//   Northlight_Tests.exe --render <preset> <midi file> <out.wav> [paramID=value ...]
//
// <preset>: a factory preset's name, the name or .xml file of a preset saved in Northlight, a .vstpreset saved by a
// host, or "init" for the default sound (see PresetLoader.h).
// paramID=value pairs change parameters afterwards, in real values (seconds, Hz, menu index, ...).
// Output: 48 kHz, 24-bit stereo; the whole MIDI file plus 2 s.

#include "RenderTool.h"
#include "PresetLoader.h"
#include "TestHelpers.h"

int RenderTool::run (const juce::StringArray& args)
{
    using namespace TestHelpers;

    if (args.size() < 3)
    {
        std::cout << "usage: --render <factory preset name|preset file|init> <midi file> <out.wav> [paramID=value ...]" << std::endl;
        return 2;
    }

    NorthlightProcessor processor;
    processor.setRateAndBufferSizeDetails (testSampleRate, testBlockSize);
    processor.prepareToPlay (testSampleRate, testBlockSize);

    const auto preset = PresetLoader::load (processor, args[0]);
    if (! preset.loaded)
    {
        std::cout << preset.source << std::endl;
        return 2;
    }

    for (int i = 3; i < args.size(); ++i)
    {
        const auto id = args[i].upToFirstOccurrenceOf ("=", false, false);
        if (processor.apvts.getParameter (id) == nullptr)
        {
            std::cout << "no parameter " << id << std::endl;
            return 2;
        }
        setValue (processor, id.toRawUTF8(), args[i].fromFirstOccurrenceOf ("=", false, false).getFloatValue());
    }

    // Start playback again with the preset in place, so Gain, the effects' settings and the chorus mode start at
    // their values instead of gliding there from the defaults during the first notes
    processor.releaseResources();
    processor.prepareToPlay (testSampleRate, testBlockSize);

    juce::MidiFile midiFile;
    juce::FileInputStream midiStream (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (! midiStream.openedOk() || ! midiFile.readFrom (midiStream))
    {
        std::cout << "can't read MIDI file " << args[1] << std::endl;
        return 2;
    }

    midiFile.convertTimestampTicksToSeconds();
    juce::MidiMessageSequence events;
    for (int t = 0; t < midiFile.getNumTracks(); ++t)
        events.addSequence (*midiFile.getTrack (t), 0.0);
    events.updateMatchedPairs();

    const int totalSamples = seconds (midiFile.getLastTimestamp() + 2.0);
    juce::AudioBuffer<float> output (2, totalSamples);
    juce::AudioBuffer<float> block (2, testBlockSize);
    int next = 0;

    for (int done = 0; done < totalSamples; done += testBlockSize)
    {
        const int n = juce::jmin (testBlockSize, totalSamples - done);
        block.setSize (2, n, false, false, true);

        juce::MidiBuffer midi;
        for (; next < events.getNumEvents(); ++next)
        {
            const auto& msg = events.getEventPointer (next)->message;
            const int pos = juce::roundToInt (msg.getTimeStamp() * testSampleRate) - done;
            if (pos >= n)
                break;
            if (msg.isNoteOnOrOff() || msg.isController() || msg.isPitchWheel())
                midi.addEvent (msg, juce::jmax (0, pos));
        }

        processor.processBlock (block, midi);
        for (int ch = 0; ch < 2; ++ch)
            output.copyFrom (ch, done, block, ch, 0, n);
    }

    const auto outFile = juce::File::getCurrentWorkingDirectory().getChildFile (args[2]);
    outFile.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (outFile.createOutputStream());
    auto writer = stream != nullptr ? wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                                       .withSampleRate (testSampleRate)
                                                                       .withNumChannels (2)
                                                                       .withBitsPerSample (24))
                                    : nullptr;
    if (writer == nullptr)
    {
        std::cout << "can't write " << args[2] << std::endl;
        return 2;
    }

    writer->writeFromAudioSampleBuffer (output, 0, totalSamples);
    std::cout << "wrote " << outFile.getFullPathName() << " (" << totalSamples / testSampleRate << " s, peak "
              << juce::Decibels::gainToDecibels (output.getMagnitude (0, totalSamples)) << " dBFS)" << std::endl;
    return 0;
}
