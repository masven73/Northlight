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
        // Never touch the real %APPDATA% presets: work in a temporary folder
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getNonexistentChildFile ("NorthlightTests", "");

        testUserPresetRoundTrip (folder);
        testPluginStateRoundTrip();
        testUnlistedValuesReset();

        folder.deleteRecursively();
    }

private:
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
