#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
// Factory presets (built into the code) and user presets (XML files on disk).
//
// Index order everywhere: factory presets first, then user presets alphabetically.
// The current preset's name is stored in the plugin state, so a DAW project
// remembers it. All methods must be called on the message thread.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    int getNumPresets() const        { return getNumFactoryPresets() + userPresets.size(); }
    int getNumFactoryPresets() const;
    bool isFactoryPreset (int index) const { return index < getNumFactoryPresets(); }

    juce::String getPresetName (int index) const;
    int findPreset (const juce::String& name) const;   // -1 if not found

    // A factory preset's PresetCategory::Type (picks its submenu); -1 for user presets
    int getPresetCategory (int index) const;

    // Every preset index in the order the menu shows them: Init, then the factory presets
    // category by category (in list order within each), then the user presets.
    // Previous/next step through this order. The DAW's program numbers stay in index order.
    std::vector<int> getMenuOrder() const;

    // Name of the last loaded/saved preset, and its index (-1 if it no longer exists)
    juce::String getCurrentPresetName() const;
    int getCurrentPresetIndex() const { return findPreset (getCurrentPresetName()); }

    void loadPreset (int index);
    void loadNextPreset();
    void loadPreviousPreset();

    // Saves the current settings as a user preset (overwrites one with the same name)
    bool saveUserPreset (const juce::String& name);
    bool deleteUserPreset (int index);

    // Re-reads the user preset folder (e.g. after files were added in Explorer)
    void refreshUserPresets();

    // Where user presets are read from and saved to: Documents/Northlight/Presets unless changed
    juce::File getUserPresetFolder() const { return userPresetFolder; }
    static juce::File getDefaultUserPresetFolder();

    // Copies the presets of older versions into a new preset folder, once: only while that folder doesn't exist yet
    // (so a preset deleted from it never comes back), and only if there is something to copy. The old folders are
    // left untouched. Returns the number of presets copied.
    static int copyPresetsFromOldFolders (const juce::Array<juce::File>& oldFolders, const juce::File& newFolder);

    // Uses another folder (the unit tests use a temporary one, so they never touch real presets)
    void setUserPresetFolder (const juce::File&);

private:
    using ParameterValues = std::map<juce::String, float>;   // parameter ID -> real value

    // Sets every parameter: listed ones to their value, the rest to their default
    void applyValues (const ParameterValues&);
    void setCurrentPresetName (const juce::String&);

    juce::AudioProcessorValueTreeState& apvts;
    juce::File userPresetFolder { getDefaultUserPresetFolder() };
    juce::Array<juce::File> userPresets;

    static inline const juce::Identifier presetNameProperty { "presetName" };
    static inline const juce::String fileExtension { ".xml" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
