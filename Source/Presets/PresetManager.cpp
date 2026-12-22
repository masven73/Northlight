#include "Presets/PresetManager.h"
#include "Presets/FactoryPresets.h"

//==============================================================================
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    // Up to 1.3.0 user presets were kept in the application data folder (hidden on Windows), and before the synth was
    // renamed in a "Simple Synth" folder there
    const auto appData = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
    copyPresetsFromOldFolders ({ appData.getChildFile ("Northlight").getChildFile ("Presets"),
                                 appData.getChildFile ("Simple Synth").getChildFile ("Presets") },
                               getDefaultUserPresetFolder());
    refreshUserPresets();

    if (getCurrentPresetName().isEmpty())
        setCurrentPresetName (getFactoryPresets().front().name);
}

int PresetManager::getNumFactoryPresets() const
{
    return (int) getFactoryPresets().size();
}

juce::String PresetManager::getPresetName (int index) const
{
    if (isFactoryPreset (index))
        return index >= 0 ? getFactoryPresets()[(size_t) index].name : juce::String();

    return userPresets[index - getNumFactoryPresets()].getFileNameWithoutExtension();
}

int PresetManager::getPresetCategory (int index) const
{
    if (index < 0 || ! isFactoryPreset (index))
        return -1;

    return getFactoryPresets()[(size_t) index].category;
}

std::vector<int> PresetManager::getMenuOrder() const
{
    std::vector<int> order;
    order.reserve ((size_t) getNumPresets());

    for (int category = 0; category < PresetCategory::count; ++category)
        for (int i = 0; i < getNumFactoryPresets(); ++i)
            if (getPresetCategory (i) == category)
                order.push_back (i);

    for (int i = getNumFactoryPresets(); i < getNumPresets(); ++i)
        order.push_back (i);

    return order;
}

int PresetManager::findPreset (const juce::String& name) const
{
    for (int i = 0; i < getNumPresets(); ++i)
        if (getPresetName (i) == name)
            return i;

    return -1;
}

juce::String PresetManager::getCurrentPresetName() const
{
    return apvts.state.getProperty (presetNameProperty).toString();
}

void PresetManager::setCurrentPresetName (const juce::String& name)
{
    apvts.state.setProperty (presetNameProperty, name, nullptr);
}

//==============================================================================
void PresetManager::loadPreset (int index)
{
    if (index < 0 || index >= getNumPresets())
        return;

    ParameterValues values;

    if (isFactoryPreset (index))
    {
        values = getFactoryPresets()[(size_t) index].values;
    }
    else
    {
        // <Preset><Param id="cutoff" value="250"/>...</Preset>
        if (auto xml = juce::XmlDocument::parse (userPresets[index - getNumFactoryPresets()]))
            for (auto* param : xml->getChildWithTagNameIterator ("Param"))
                values[param->getStringAttribute ("id")] = (float) param->getDoubleAttribute ("value");
        else
            return;   // unreadable file: leave the current sound alone
    }

    applyValues (values);
    setCurrentPresetName (getPresetName (index));
}

// Steps through the menu order, wrapping around. With no current preset (e.g. it was deleted),
// next starts at the top and previous at the bottom.
void PresetManager::loadNextPreset()
{
    const auto order = getMenuOrder();
    if (order.empty())
        return;

    const auto it = std::find (order.begin(), order.end(), getCurrentPresetIndex());
    loadPreset (it == order.end() || it + 1 == order.end() ? order.front() : *(it + 1));
}

void PresetManager::loadPreviousPreset()
{
    const auto order = getMenuOrder();
    if (order.empty())
        return;

    const auto it = std::find (order.begin(), order.end(), getCurrentPresetIndex());
    loadPreset (it == order.end() || it == order.begin() ? order.back() : *(it - 1));
}

void PresetManager::applyValues (const ParameterValues& values)
{
    for (auto* p : apvts.processor.getParameters())
    {
        auto* param = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (param == nullptr)
            continue;

        const auto it = values.find (param->getParameterID());
        const auto normalised = it != values.end() ? param->convertTo0to1 (it->second)
                                                   : param->getDefaultValue();

        // Notifies the host too, so automation/undo in the DAW sees the change
        param->beginChangeGesture();
        param->setValueNotifyingHost (normalised);
        param->endChangeGesture();
    }
}

//==============================================================================
bool PresetManager::saveUserPreset (const juce::String& name)
{
    const auto fileName = juce::File::createLegalFileName (name.trim());
    if (fileName.isEmpty())
        return false;

    juce::XmlElement xml ("Preset");
    for (auto* p : apvts.processor.getParameters())
    {
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            auto* child = xml.createNewChildElement ("Param");
            child->setAttribute ("id", param->getParameterID());
            child->setAttribute ("value", param->convertFrom0to1 (param->getValue()));
        }
    }

    const auto folder = getUserPresetFolder();
    if (! folder.createDirectory())
        return false;

    if (! xml.writeTo (folder.getChildFile (fileName + fileExtension)))
        return false;

    refreshUserPresets();
    setCurrentPresetName (fileName);
    return true;
}

bool PresetManager::deleteUserPreset (int index)
{
    if (index < getNumFactoryPresets() || index >= getNumPresets())
        return false;

    if (! userPresets[index - getNumFactoryPresets()].deleteFile())
        return false;

    refreshUserPresets();
    return true;
}

void PresetManager::refreshUserPresets()
{
    userPresets = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*" + fileExtension);
    userPresets.sort();
}

juce::File PresetManager::getDefaultUserPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Northlight")
               .getChildFile ("Presets");
}

void PresetManager::setUserPresetFolder (const juce::File& folder)
{
    userPresetFolder = folder;
    refreshUserPresets();
}

int PresetManager::copyPresetsFromOldFolders (const juce::Array<juce::File>& oldFolders, const juce::File& newFolder)
{
    if (newFolder.exists())
        return 0;

    int copied = 0;
    for (const auto& oldFolder : oldFolders)   // the first folder wins when two hold a preset with the same name
    {
        if (! oldFolder.isDirectory())
            continue;

        for (const auto& file : oldFolder.findChildFiles (juce::File::findFiles, false, "*" + fileExtension))
        {
            const auto target = newFolder.getChildFile (file.getFileName());
            if (! target.exists() && newFolder.createDirectory() && file.copyFileTo (target))
                ++copied;
        }
    }
    return copied;
}
