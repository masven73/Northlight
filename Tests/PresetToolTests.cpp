#include "PresetLoader.h"
#include "PresetTool.h"
#include "TestHelpers.h"
#include "Presets/FactoryPresets.h"

using namespace TestHelpers;

//==============================================================================
class PresetToolTests : public juce::UnitTest
{
public:
    PresetToolTests() : juce::UnitTest ("Preset to C++", "Presets") {}

    void runTest() override
    {
        beginTest ("Every parameter has its place in an entry, once");
        {
            NorthlightProcessor processor;
            const auto order = PresetTool::getParameterOrder();
            for (auto* p : processor.getParameters())
            {
                const auto id = dynamic_cast<juce::RangedAudioParameter*> (p)->getParameterID();
                expect (order.contains (id), id + " is missing in PresetTool.cpp");
            }
            expectEquals (order.size(), processor.getParameters().size());
        }

        beginTest ("Every choice of every menu is written with its name");
        {
            NorthlightProcessor processor;
            for (auto* p : processor.getParameters())
            {
                auto* menu = dynamic_cast<juce::AudioParameterChoice*> (p);
                if (menu == nullptr)
                    continue;

                juce::StringArray names;
                for (int i = 0; i < menu->choices.size(); ++i)
                {
                    menu->setValueNotifyingHost (menu->convertTo0to1 ((float) i));
                    float value = -1.0f;
                    const auto text = PresetTool::getValueText (*menu, value);
                    expectEquals (value, (float) i);

                    if (auto& base = static_cast<juce::RangedAudioParameter&> (*menu); juce::approximatelyEqual (base.getValue(), base.getDefaultValue()))
                        expect (text.isEmpty());
                    else
                        expect (text.contains ("::"), menu->getParameterID() + ": no name for " + menu->choices[i]);
                    names.addIfNotAlreadyThere (text);
                }
                expectEquals (names.size(), menu->choices.size(), menu->getParameterID());
            }
        }

        beginTest ("An entry lists only what differs from the defaults, rounded, one line per section");
        {
            NorthlightProcessor processor;
            expectEquals (PresetTool::createEntry (processor, "Init", "init").trim(), juce::String ("{ \"Init\", Cat::init,            {} },"));

            setValue (processor, ParamID::wave, (float) Waveform::square);
            setValue (processor, ParamID::osc2Octave, -1.0f);
            setValue (processor, ParamID::osc2Mix, 0.43271f);
            setValue (processor, ParamID::cutoff, 1234.56f);
            setValue (processor, ParamID::sustain, 0.8002f);   // as good as the default, 0.8
            setValue (processor, ParamID::attack, 0.0023456f);
            setValue (processor, ParamID::arpOn, 1.0f);
            setValue (processor, ParamID::arpSync, (float) SyncDivision::eighth);
            setValue (processor, ParamID::gain, -14.0f);

            const juce::String indent = juce::String::repeatedString (" ", 42);
            expectEquals (PresetTool::createEntry (processor, "Test", "pad"),
                          "        { \"Test\", Cat::pad,             { { wave, Waveform::square }, { osc2Octave, -1.0f }, { osc2Mix, 0.433f },\n"
                          + indent + "{ attack, 0.00235f },\n"
                          + indent + "{ cutoff, 1235.0f },\n"
                          + indent + "{ arpOn, 1.0f }, { arpSync, SyncDivision::eighth },\n"
                          + indent + "{ gain, -14.0f } } },\n");
        }

        beginTest ("Every factory preset keeps its sound: no value moves by more than a hair");
        {
            NorthlightProcessor processor;
            for (int i = 0; i < processor.getNumPrograms(); ++i)
            {
                processor.setCurrentProgram (i);
                float largest = 0.0f;
                for (auto* p : processor.getParameters())
                {
                    auto& parameter = *dynamic_cast<juce::RangedAudioParameter*> (p);
                    float value = 0.0f;
                    PresetTool::getValueText (parameter, value);
                    largest = juce::jmax (largest, std::abs (parameter.convertTo0to1 (value) - parameter.getValue()));
                }
                expectLessThan (largest, 0.0005f, processor.getProgramName (i));
            }
        }

        beginTest ("A preset saved in Northlight is read from its file, also with a factory preset's name");
        {
            const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                    .getChildFile ("Northlight preset tool test " + juce::Uuid().toString());
            NorthlightProcessor source;
            source.presetManager.setUserPresetFolder (folder);
            setValue (source, ParamID::cutoff, 777.0f);
            setValue (source, ParamID::voiceDrift, 0.25f);
            expect (source.presetManager.saveUserPreset ("Warm Pad"));

            NorthlightProcessor processor;
            const auto result = PresetLoader::load (processor, folder.getChildFile ("Warm Pad.xml").getFullPathName());
            expect (result.loaded, result.source);
            expectEquals (result.name, juce::String ("Warm Pad"));
            expectWithinAbsoluteError (getValue (processor, ParamID::cutoff), 777.0f, 0.1f);
            expectWithinAbsoluteError (getValue (processor, ParamID::voiceDrift), 0.25f, 0.0001f);

            const auto text = folder.getChildFile ("notes.xml");
            expect (text.replaceWithText ("<Shopping/>"));
            expect (! PresetLoader::load (processor, text.getFullPathName()).loaded);
            expect (! PresetLoader::load (processor, "No such preset").loaded);

            folder.deleteRecursively();
        }
    }
};

static PresetToolTests presetToolTests;
