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
                    expect (juce::exactlyEqual (value, std::floor (value)), where + "must be a whole number");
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

        beginTest ("Only Init has the Init category, and every other category has presets");
        int perCategory[PresetCategory::count] = {};
        for (size_t i = 0; i < getFactoryPresets().size(); ++i)
        {
            const auto& preset = getFactoryPresets()[i];
            expect (preset.category >= 0 && preset.category < PresetCategory::count, juce::String (preset.name) + ": no such category");
            expect ((preset.category == PresetCategory::init) == (i == 0), juce::String (preset.name) + ": only Init has the Init category");
            ++perCategory[preset.category];
        }
        for (int c = 0; c < PresetCategory::count; ++c)
            expect (perCategory[c] > 0, "empty category: " + PresetCategory::names[c]);
        expectEquals (PresetCategory::names.size(), (int) PresetCategory::count);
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

            // After the release, delay and reverb keep sounding for the tail the processor reports
            const auto release     = getValue (processor, ParamID::release);
            const auto effectsTail = processor.getTailLengthSeconds();

            // Held until the slowest envelope (amp, filter or pitch) has peaked, so slow swells are measured at full level
            const auto slowest = juce::jmax (getValue (processor, ParamID::attack), getValue (processor, ParamID::filterAttack),
                                             getValue (processor, ParamID::pitchEnvDecay));
            const auto held  = render (processor, seconds (1.0 + slowest), noteOns (chord, 127));
            const auto tail  = render (processor, seconds (release + effectsTail + 0.1), noteOffs (chord));
            const auto after = render (processor, seconds (0.1));
            const auto peak  = juce::jmax (held.peak, tail.peak);   // echoes can add up after the notes stop

            logMessage ("    peak " + juce::String (juce::Decibels::gainToDecibels (peak), 1) + " dBFS"
                        + (effectsTail > 0.0 ? ", effects tail " + juce::String (effectsTail, 1) + " s" : juce::String()));

            expect (held.allFinite && tail.allFinite && after.allFinite, "output contains NaN or infinity");
            expect (held.peak > juce::Decibels::decibelsToGain (-50.0f),
                    "almost silent: peak " + juce::String (juce::Decibels::gainToDecibels (held.peak), 1) + " dBFS");
            expect (peak < 1.0f, "clips: peak " + juce::String (juce::Decibels::gainToDecibels (peak), 1) + " dBFS");

            // Without effects: exactly silent. With delay/reverb: below -60 dB (they fade, never quite reach 0).
            expect (isSilent (after.peak, peak, effectsTail), "still sounding after the release time and effects tail");

            // A short note, released while the envelope is still in its attack or decay
            const auto shortHeld = render (processor, seconds (0.03), noteOns ({ 60 }, 100));
            const auto shortTail = render (processor, seconds (release + effectsTail + 0.1), noteOffs ({ 60 }));
            expect (isSilent (render (processor, seconds (0.1)).peak, juce::jmax (shortHeld.peak, shortTail.peak), effectsTail),
                    "a short note is still sounding after the release time and effects tail");
        }
    }

private:
    static bool isSilent (float peakAfter, float peakWhilePlaying, double effectsTail)
    {
        return effectsTail > 0.0 ? peakAfter < peakWhilePlaying * 0.001f
                                 : juce::exactlyEqual (peakAfter, 0.0f);
    }
};

static PresetRenderTests presetRenderTests;
