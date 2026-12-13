// Renders a MIDI file through Northlight to a WAV file, for listening to and analysing a preset
// (e.g. next to a recording of another synth playing the same file).
//
//   Northlight_Tests.exe --render <preset> <midi file> <out.wav> [paramID=value ...]
//
// <preset>: a factory preset's name, a Northlight user preset (.xml), a .vstpreset saved by a host, or "init" for
// the default sound.
// paramID=value pairs change parameters afterwards, in real values (seconds, Hz, menu index, ...).
// Output: 48 kHz, 24-bit stereo; the whole MIDI file plus 2 s.

#include "RenderTool.h"
#include "TestHelpers.h"

namespace
{
    // The plugin state is XML with a PARAMETERS root. A .vstpreset has it inside its binary container.
    std::unique_ptr<juce::XmlElement> loadPresetXml (const juce::File& file)
    {
        juce::MemoryBlock data;
        if (! file.loadFileAsData (data))
            return nullptr;

        // Searched as raw bytes: the binary parts around the XML aren't valid text
        const std::string bytes (static_cast<const char*> (data.getData()), data.getSize());
        const std::string endTag = "</PARAMETERS>";
        const auto start = bytes.find ("<PARAMETERS");
        const auto end   = bytes.find (endTag);
        if (start == std::string::npos || end == std::string::npos || end < start)
            return nullptr;

        return juce::parseXML (juce::String::fromUTF8 (bytes.data() + start, (int) (end + endTag.size() - start)));
    }
}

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

    int factoryIndex = -1;
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        if (processor.getProgramName (i) == args[0])
            factoryIndex = i;

    if (factoryIndex >= 0)
    {
        processor.setCurrentProgram (factoryIndex);
    }
    else if (args[0] != "init")
    {
        auto xml = loadPresetXml (juce::File::getCurrentWorkingDirectory().getChildFile (args[0]));
        if (xml == nullptr)
        {
            std::cout << "can't read a preset from " << args[0] << std::endl;
            return 2;
        }
        processor.apvts.replaceState (juce::ValueTree::fromXml (*xml));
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
