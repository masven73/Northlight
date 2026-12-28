#include "TestHelpers.h"

using namespace TestHelpers;

//==============================================================================
// User presets and DAW project state must come back exactly as they were saved.
class StateTests : public juce::UnitTest
{
public:
    StateTests() : juce::UnitTest ("Presets and plugin state", "State") {}

    void runTest() override
    {
        // Never touch the real presets: work in a temporary folder
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getNonexistentChildFile ("NorthlightTests", "");

        testUserPresetRoundTrip (folder);
        testMenuOrder (folder);
        testPluginStateRoundTrip();
        testStateAfterInBetweenValues();
        testUnlistedValuesReset();
        testCopyFromOldFolders (folder);

        folder.deleteRecursively();
    }

private:
    void testCopyFromOldFolders (const juce::File& folder)
    {
        beginTest ("Presets of older versions are copied to the new folder once, without overwriting or deleting");

        const auto oldA = folder.getChildFile ("OldNorthlight"), oldB = folder.getChildFile ("OldSimpleSynth");
        const auto newFolder = folder.getChildFile ("Documents").getChildFile ("Presets");
        auto write = [] (const juce::File& dir, const juce::String& fileName, const juce::String& text)
        {
            dir.createDirectory();
            return dir.getChildFile (fileName).replaceWithText (text);
        };
        expect (write (oldA, "Bass.xml", "A") && write (oldA, "Pad.xml", "A") && write (oldA, "notes.txt", "A"));
        expect (write (oldB, "Pad.xml", "B") && write (oldB, "Lead.xml", "B"));

        expectEquals (PresetManager::copyPresetsFromOldFolders ({ oldA, oldB }, newFolder), 3, "Bass, Pad and Lead");
        expectEquals (newFolder.getChildFile ("Pad.xml").loadFileAsString(), juce::String ("A"), "the first old folder wins");
        expectEquals (newFolder.getChildFile ("Lead.xml").loadFileAsString(), juce::String ("B"));
        expect (! newFolder.getChildFile ("notes.txt").exists(), "only presets are copied");
        expect (oldA.getChildFile ("Bass.xml").existsAsFile() && oldB.getChildFile ("Lead.xml").existsAsFile(),
                "the old folders are left as they were");

        // Once the new folder exists nothing is copied again: a deleted preset stays deleted, edits are kept
        expect (newFolder.getChildFile ("Bass.xml").deleteFile());
        expect (newFolder.getChildFile ("Pad.xml").replaceWithText ("edited"));
        expectEquals (PresetManager::copyPresetsFromOldFolders ({ oldA, oldB }, newFolder), 0);
        expect (! newFolder.getChildFile ("Bass.xml").exists(), "a deleted preset doesn't come back");
        expectEquals (newFolder.getChildFile ("Pad.xml").loadFileAsString(), juce::String ("edited"));

        // Nothing to copy: the new folder isn't created (it appears with the first saved preset)
        const auto emptyNew = folder.getChildFile ("Documents2").getChildFile ("Presets");
        expectEquals (PresetManager::copyPresetsFromOldFolders ({ folder.getChildFile ("Missing") }, emptyNew), 0);
        expect (! emptyNew.exists());

        beginTest ("User presets are kept in the Documents folder");
        expect (PresetManager::getDefaultUserPresetFolder().isAChildOf (
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)));
    }

    void testMenuOrder (const juce::File& folder)
    {
        beginTest ("Menu order: Init, factory presets by category, then user presets; each preset once");

        NorthlightProcessor processor;
        auto& presets = processor.presetManager;
        presets.setUserPresetFolder (folder);
        expect (presets.saveUserPreset ("Menu Test"), "saving failed");

        const auto order = presets.getMenuOrder();
        expectEquals ((int) order.size(), presets.getNumPresets());

        std::vector<int> sorted (order);
        std::sort (sorted.begin(), sorted.end());
        for (int i = 0; i < (int) sorted.size(); ++i)
            expectEquals (sorted[(size_t) i], i, "every preset exactly once");

        expectEquals (order.front(), 0, "Init first");
        expectEquals (order.back(), presets.findPreset ("Menu Test"), "user presets last");

        for (size_t i = 1; i < order.size(); ++i)
        {
            const auto a = order[i - 1], b = order[i];
            if (presets.isFactoryPreset (a) && presets.isFactoryPreset (b))
            {
                const auto catA = presets.getPresetCategory (a), catB = presets.getPresetCategory (b);
                expect (catA < catB || (catA == catB && a < b),
                        presets.getPresetName (b) + " is out of order (categories in order, list order within one)");
            }
        }

        beginTest ("Previous and next step through the menu order and wrap around");
        presets.loadPreset (order.back());
        presets.loadNextPreset();
        expectEquals (presets.getCurrentPresetIndex(), order.front(), "next after the last goes to the first");
        presets.loadPreviousPreset();
        expectEquals (presets.getCurrentPresetIndex(), order.back(), "previous before the first goes to the last");

        for (size_t i = 0; i + 1 < order.size(); ++i)
        {
            presets.loadPreset (order[i]);
            presets.loadNextPreset();
            expectEquals (presets.getCurrentPresetIndex(), order[i + 1], "next after " + presets.getPresetName (order[i]));
            presets.loadPreviousPreset();
            expectEquals (presets.getCurrentPresetIndex(), order[i], "previous before " + presets.getPresetName (order[i + 1]));
        }

        expect (presets.deleteUserPreset (presets.findPreset ("Menu Test")));
    }

    void testUserPresetRoundTrip (const juce::File& folder)
    {
        beginTest ("A saved user preset loads back with the same values");

        NorthlightProcessor processor;
        auto& presets = processor.presetManager;
        presets.setUserPresetFolder (folder);
        expectEquals (presets.getNumPresets(), presets.getNumFactoryPresets(), "temporary folder should start empty");

        presets.loadPreset (presets.findPreset ("PWM Strings"));
        setValue (processor, ParamID::cutoff, 1234.0f);
        setValue (processor, ParamID::osc2Semi, -5.0f);
        const auto saved = getAllValues (processor);

        expect (presets.saveUserPreset ("Test Preset"), "saving failed");
        expect (folder.getChildFile ("Test Preset.xml").existsAsFile(), "no file written");
        expectEquals (presets.getCurrentPresetName(), juce::String ("Test Preset"));

        presets.loadPreset (0);   // Init: everything back to default
        expect (getAllValues (processor) != saved, "Init should differ from the saved preset");

        const auto index = presets.findPreset ("Test Preset");
        expect (index >= presets.getNumFactoryPresets(), "saved preset not listed as a user preset");
        presets.loadPreset (index);
        expectValuesEqual (getAllValues (processor), saved);

        beginTest ("Deleting a user preset removes it");
        expect (presets.deleteUserPreset (index));
        expectEquals (presets.findPreset ("Test Preset"), -1);
        expect (! folder.getChildFile ("Test Preset.xml").exists());

        beginTest ("Factory presets can't be deleted");
        expect (! presets.deleteUserPreset (0));
    }

    void testPluginStateRoundTrip()
    {
        beginTest ("Plugin state (what a DAW project stores) restores every parameter and the preset name");

        NorthlightProcessor original;
        original.presetManager.loadPreset (original.presetManager.findPreset ("Wobble Bass"));
        setValue (original, ParamID::lfoRate, 4.25f);

        juce::MemoryBlock state;
        original.getStateInformation (state);

        NorthlightProcessor restored;
        restored.setStateInformation (state.getData(), (int) state.getSize());

        expectValuesEqual (getAllValues (restored), getAllValues (original));
        expectEquals (restored.presetManager.getCurrentPresetName(), juce::String ("Wobble Bass"));
    }

    void testStateAfterInBetweenValues()
    {
        beginTest ("Plugin state restores every parameter also when the host has sent values between two steps");

        NorthlightProcessor processor;
        juce::MemoryBlock state;
        processor.getStateInformation (state);
        const auto saved = getHostValues (processor);

        // A host may send any number from 0 to 1, also to switches and menus
        for (const auto sent : { 0.1f, 0.3f, 0.45f, 0.7f, 0.9f })
        {
            for (auto* param : processor.getParameters())
                param->setValueNotifyingHost (sent);

            processor.setStateInformation (state.getData(), (int) state.getSize());
            expectValuesEqual (getHostValues (processor), saved);
        }
    }

    // The values as the host sees them (0 to 1)
    static std::vector<float> getHostValues (const NorthlightProcessor& processor)
    {
        std::vector<float> values;
        for (const auto* param : processor.getParameters())
            values.push_back (param->getValue());
        return values;
    }

    void testUnlistedValuesReset()
    {
        beginTest ("Loading a preset resets parameters it doesn't list to their defaults");

        NorthlightProcessor processor;
        setValue (processor, ParamID::lfoDepth, 0.7f);
        setValue (processor, ParamID::osc2Mix, 0.9f);

        processor.presetManager.loadPreset (processor.presetManager.findPreset ("Acid Bass"));   // one saw, no LFO

        expectWithinAbsoluteError (getValue (processor, ParamID::lfoDepth), 0.0f, 1.0e-6f);
        expectWithinAbsoluteError (getValue (processor, ParamID::osc2Mix),  0.0f, 1.0e-6f);
    }

    void expectValuesEqual (const std::vector<float>& actual, const std::vector<float>& expected)
    {
        expectEquals ((int) actual.size(), (int) expected.size());

        // A throwaway processor, only for the parameter IDs in failure messages
        NorthlightProcessor names;
        const auto& params = names.getParameters();

        for (size_t i = 0; i < juce::jmin (actual.size(), expected.size()); ++i)
        {
            const auto* param = dynamic_cast<juce::RangedAudioParameter*> (params[(int) i]);
            expectWithinAbsoluteError (actual[i], expected[i], 1.0e-5f, param != nullptr ? param->getParameterID() : juce::String ((int) i));
        }
    }
};

static StateTests stateTests;
