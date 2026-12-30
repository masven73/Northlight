#include "PresetLoader.h"

namespace
{
    // The plugin state is XML with a PARAMETERS root. A .vstpreset has it inside its binary container.
    std::unique_ptr<juce::XmlElement> findPluginState (const juce::File& file)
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

    // A preset saved with the Save button, loaded by the synth's own code
    bool loadUserPreset (PresetManager& presets, const juce::File& file)
    {
        const auto xml = juce::parseXML (file);
        if (xml == nullptr || ! xml->hasTagName ("Preset"))
            return false;

        const auto previousFolder = presets.getUserPresetFolder();
        presets.setUserPresetFolder (file.getParentDirectory());

        bool loaded = false;
        for (int i = presets.getNumFactoryPresets(); i < presets.getNumPresets() && ! loaded; ++i)
        {
            if (presets.getPresetName (i) == file.getFileNameWithoutExtension())
            {
                presets.loadPreset (i);
                loaded = true;
            }
        }

        presets.setUserPresetFolder (previousFolder);
        return loaded;
    }
}

PresetLoader::Result PresetLoader::load (NorthlightProcessor& processor, const juce::String& preset)
{
    if (preset == "init")
        return { true, "Init", "the default sound" };

    for (int i = 0; i < processor.getNumPrograms(); ++i)
    {
        if (processor.getProgramName (i) == preset)
        {
            processor.setCurrentProgram (i);
            return { true, preset, "factory preset" };
        }
    }

    auto file = juce::File::getCurrentWorkingDirectory().getChildFile (preset);
    if (! file.existsAsFile())
        file = PresetManager::getDefaultUserPresetFolder().getChildFile (preset + ".xml");

    if (! file.existsAsFile())
        return { false, preset, "no factory preset, file or saved preset called " + preset };

    if (auto state = findPluginState (file))
        processor.apvts.replaceState (juce::ValueTree::fromXml (*state));
    else if (! loadUserPreset (processor.presetManager, file))
        return { false, preset, "no Northlight preset in " + file.getFullPathName() };

    return { true, file.getFileNameWithoutExtension(), file.getFullPathName() };
}
