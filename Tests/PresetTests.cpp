#include "TestHelpers.h"
#include "Presets/FactoryPresets.h"

using namespace TestHelpers;

//==============================================================================
// The factory preset table only stores numbers: check they are values the parameters can take.
class FactoryPresetDataTests : public juce::UnitTest
{
public:
    FactoryPresetDataTests() : juce::UnitTest ("Factory preset data", "Presets") {}

    void runTest() override
    {
        NorthlightProcessor processor;

        beginTest ("Every value is within its parameter's range");
        for (const auto& preset : getFactoryPresets())
        {
            for (const auto& [id, value] : preset.values)
            {
                const auto where = juce::String (preset.name) + ", " + id + " = " + juce::String (value) + ": ";
                auto* param = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (id));

                expect (param != nullptr, where + "no such parameter");
                if (param == nullptr)
                    continue;

                const auto& range = param->getNormalisableRange();
                expect (value >= range.start && value <= range.end,
                        where + "outside " + juce::String (range.start) + ".." + juce::String (range.end));

                // Menus and whole-number parameters can't store fractions
                if (dynamic_cast<juce::AudioParameterChoice*> (param) != nullptr || dynamic_cast<juce::AudioParameterInt*> (param) != nullptr)
                    expect (value == std::floor (value), where + "must be a whole number");
            }
        }

        beginTest ("Names are unique and not empty");
        juce::StringArray names;
        for (const auto& preset : getFactoryPresets())
        {
            expect (juce::String (preset.name).isNotEmpty(), "a preset has no name");
            expect (! names.contains (preset.name), juce::String ("duplicate name: ") + preset.name);
            names.add (preset.name);
        }

        beginTest ("The first preset is Init, with every parameter at its default");
        expectEquals (juce::String (getFactoryPresets().front().name), juce::String ("Init"));
        expect (getFactoryPresets().front().values.empty());
    }
};

static FactoryPresetDataTests factoryPresetDataTests;

//==============================================================================
// Plays a chord on every factory preset through the real processor. Catches presets
// (or DSP changes) that blow up, go silent, clip, or keep sounding after the release.
class PresetRenderTests : public juce::UnitTest
{
public:
    PresetRenderTests() : juce::UnitTest ("Render every preset", "Presets") {}

    void runTest() override
    {
        NorthlightProcessor processor;
        auto& presets = processor.presetManager;

        // A four-note chord across the range, including a high note (aliasing, filter limits)
        const auto chord = { 36, 52, 55, 84 };

        for (int i = 0; i < presets.getNumFactoryPresets(); ++i)
        {
            const auto presetName = presets.getPresetName (i);
            beginTest (presetName);

            presets.loadPreset (i);
            processor.prepareToPlay (testSampleRate, testBlockSize);

            const auto held  = render (processor, seconds (1.0), noteOns (chord, 127));
            const auto tail  = render (processor, seconds (getValue (processor, ParamID::release) + 0.1), noteOffs (chord));
            const auto after = render (processor, seconds (0.1));

            logMessage ("    peak " + juce::String (juce::Decibels::gainToDecibels (held.peak), 1) + " dBFS");

            expect (held.allFinite && tail.allFinite && after.allFinite, "output contains NaN or infinity");
            expect (held.peak > juce::Decibels::decibelsToGain (-50.0f),
                    "almost silent: peak " + juce::String (juce::Decibels::gainToDecibels (held.peak), 1) + " dBFS");
            expect (held.peak < 1.0f,
                    "clips: peak " + juce::String (juce::Decibels::gainToDecibels (held.peak), 1) + " dBFS");
            expect (after.peak == 0.0f, "still sounding after the release time");

            // A short note, released while the envelope is still in its attack or decay
            render (processor, seconds (0.03), noteOns ({ 60 }, 100));
            render (processor, seconds (getValue (processor, ParamID::release) + 0.1), noteOffs ({ 60 }));
            expect (render (processor, seconds (0.1)).peak == 0.0f, "a short note is still sounding after the release time");
        }
    }
};

static PresetRenderTests presetRenderTests;
