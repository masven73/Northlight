// Turns a preset into C++ for the built-in presets, so a sound can be made by ear, saved, and then added to the synth.
//
//   Northlight_Tests.exe --preset-to-cpp <preset> [category]
//
// <preset>: the name of a preset saved in Northlight, its .xml file, a .vstpreset or a factory preset's name
// (see PresetLoader.h). [category]: the preset menu's submenu as in PresetCategory (bass, lead, pad, ...).
//
// Paste the entry last in the list in Source/Presets/FactoryPresets.cpp, and write a comment above it.
// Values are rounded to three digits, or more where the knob would otherwise move by more than 1/2000 of its range.

#include "PresetTool.h"
#include "PresetLoader.h"
#include "Parameters.h"
#include "Presets/FactoryPresets.h"

namespace
{
    // The name comes from the code itself, so the compiler checks that it exists
    struct NamedValue
    {
        int value;
        const char* name;
    };

    #define NAMED(x) { (int) x, #x }

    using NamedValues = std::vector<NamedValue>;

    const NamedValues& getCategories()
    {
        namespace Cat = PresetCategory;
        static const NamedValues values { NAMED (Cat::init), NAMED (Cat::bass), NAMED (Cat::lead), NAMED (Cat::brass), NAMED (Cat::pad),
                                          NAMED (Cat::keys), NAMED (Cat::pluck), NAMED (Cat::arp), NAMED (Cat::drums), NAMED (Cat::fx), NAMED (Cat::lukas) };
        return values;
    }

    // The menu parameters and their choices. A new menu goes in here, and so does a new choice (PresetToolTests checks).
    const std::map<juce::String, NamedValues>& getMenus()
    {
        static const NamedValues waveforms   { NAMED (Waveform::sine), NAMED (Waveform::saw), NAMED (Waveform::square),
                                               NAMED (Waveform::triangle), NAMED (Waveform::pulse), NAMED (Waveform::noise) };
        static const NamedValues lfoShapes   { NAMED (LfoShape::sine), NAMED (LfoShape::triangle), NAMED (LfoShape::saw), NAMED (LfoShape::square),
                                               NAMED (LfoShape::randomSteps), NAMED (LfoShape::sawDown), NAMED (LfoShape::smoothRandom) };
        static const NamedValues lfoTargets  { NAMED (LfoTarget::cutoff), NAMED (LfoTarget::pitch), NAMED (LfoTarget::volume),
                                               NAMED (LfoTarget::pulseWidth), NAMED (LfoTarget::osc2Pitch), NAMED (LfoTarget::fm), NAMED (LfoTarget::pan) };
        static const NamedValues divisions   { NAMED (SyncDivision::off), NAMED (SyncDivision::thirtySecond), NAMED (SyncDivision::sixteenthTriplet),
                                               NAMED (SyncDivision::sixteenth), NAMED (SyncDivision::eighthTriplet), NAMED (SyncDivision::sixteenthDotted),
                                               NAMED (SyncDivision::eighth), NAMED (SyncDivision::quarterTriplet), NAMED (SyncDivision::eighthDotted),
                                               NAMED (SyncDivision::quarter), NAMED (SyncDivision::halfTriplet), NAMED (SyncDivision::quarterDotted),
                                               NAMED (SyncDivision::half), NAMED (SyncDivision::halfDotted), NAMED (SyncDivision::oneBar),
                                               NAMED (SyncDivision::twoBars), NAMED (SyncDivision::fourBars) };
        static const NamedValues curves      { NAMED (EnvCurve::linear), NAMED (EnvCurve::analog) };

        static const std::map<juce::String, NamedValues> menus
        {
            { ParamID::wave,           waveforms },
            { ParamID::osc2Wave,       waveforms },
            { ParamID::subWave,        { NAMED (SubWave::square), NAMED (SubWave::sine) } },
            { ParamID::subOctave,      { NAMED (SubOctave::down1), NAMED (SubOctave::down2) } },
            { ParamID::unisonPhase,    { NAMED (UnisonPhase::randomStart), NAMED (UnisonPhase::syncedStart) } },
            { ParamID::voiceMode,      { NAMED (VoiceMode::poly), NAMED (VoiceMode::mono), NAMED (VoiceMode::legato) } },
            { ParamID::ampEnvCurve,    curves },
            { ParamID::filterEnvCurve, curves },
            { ParamID::filterType,     { NAMED (FilterType::lowPass), NAMED (FilterType::highPass), NAMED (FilterType::bandPass) } },
            { ParamID::filterSlope,    { NAMED (FilterSlope::db12), NAMED (FilterSlope::db24) } },
            { ParamID::pitchEnvTarget, { NAMED (PitchEnvTarget::bothOscs), NAMED (PitchEnvTarget::osc2), NAMED (PitchEnvTarget::fm) } },
            { ParamID::lfoShape,       lfoShapes },
            { ParamID::lfoTarget,      lfoTargets },
            { ParamID::lfoSync,        divisions },
            { ParamID::lfo2Shape,      lfoShapes },
            { ParamID::lfo2Target,     lfoTargets },
            { ParamID::lfo2Sync,       divisions },
            { ParamID::arpMode,        { NAMED (ArpMode::up), NAMED (ArpMode::down), NAMED (ArpMode::upDown), NAMED (ArpMode::randomOrder) } },
            { ParamID::arpRange,       { NAMED (ArpRange::oneOctave), NAMED (ArpRange::twoOctaves), NAMED (ArpRange::threeOctaves) } },
            { ParamID::arpSync,        divisions },
            { ParamID::chorusMode,     { NAMED (ChorusMode::classic), NAMED (ChorusMode::one), NAMED (ChorusMode::two), NAMED (ChorusMode::oneAndTwo) } },
            { ParamID::delayMode,      { NAMED (DelayMode::stereo), NAMED (DelayMode::pingPong) } },
            { ParamID::delaySync,      divisions },
        };
        return menus;
    }

    #undef NAMED

    // One line in the entry for each, in the order FactoryPresets.cpp has them. An ID is also its constant's name in ParamID.
    const std::vector<juce::StringArray>& getLines()
    {
        using namespace ParamID;
        static const std::vector<juce::StringArray> lines
        {
            { wave, pulseWidth, osc2Wave, osc2PulseWidth, osc2Sync, osc2Octave, osc2Semi, osc2Detune, osc2Mix, osc2Ring, osc2Fm },
            { subWave, subOctave, subMix, noiseMix },
            { unisonVoices, unisonDetune, unisonWidth, unisonPhase, voiceSpread, voiceDrift },
            { voiceMode, glide },
            { ampEnvCurve, attack, decay, sustain, release, ampVelocity },
            { filterType, cutoff, filterSlope, resonance, filterDrive, filterKeyTrack, filterVelocity, filterEnvAmount },
            { filterEnvCurve, filterAttack, filterDecay, filterSustain, filterRelease },
            { pitchEnvTarget, pitchEnvAmount, pitchEnvAttack, pitchEnvDecay },
            { lfoShape, lfoTarget, lfoSync, lfoRate, lfoFadeIn, lfoDepth, lfoFree },
            { lfo2Shape, lfo2Target, lfo2Sync, lfo2Rate, lfo2FadeIn, lfo2Depth, lfo2Free },
            { arpOn, arpHold, arpMode, arpRange, arpSync, arpRate, arpGate },
            { chorusMode, chorusRate, chorusDepth, chorusMix },
            { delayMode, delaySync, delayTime, delayFeedback, delayTone, delayMix },
            { reverbSize, reverbDamping, reverbMix },
            { bendRange, vibRate, gain },
        };
        return lines;
    }

    // Three digits (0.433f, 12.3f) or more, and never less than whole numbers (1235.0f)
    juce::String toFloatText (double value, int extraDigits)
    {
        const int magnitude = juce::exactlyEqual (value, 0.0) ? 0 : (int) std::floor (std::log10 (std::abs (value)));
        const int decimals  = juce::jlimit (0, 7, 2 + extraDigits - magnitude);
        const double factor = std::pow (10.0, decimals);
        juce::String text (std::round (value * factor) / factor, juce::jmax (1, decimals));

        while (text.endsWithChar ('0') && ! text.endsWith (".0"))
            text = text.dropLastCharacters (1);

        return text == "-0.0" ? "0.0f" : text + "f";
    }
}

//==============================================================================
juce::String PresetTool::getValueText (juce::RangedAudioParameter& parameter, float& value)
{
    value = parameter.convertFrom0to1 (parameter.getValue());
    const float defaultValue = parameter.convertFrom0to1 (parameter.getDefaultValue());

    const auto menu = getMenus().find (parameter.getParameterID());
    if (menu != getMenus().end())
    {
        const int choice = juce::roundToInt (value);
        for (const auto& named : menu->second)
            if (named.value == choice)
                return choice == juce::roundToInt (defaultValue) ? juce::String() : juce::String (named.name);
    }

    constexpr float closeEnough = 0.0005f;   // of the knob's range
    if (std::abs (parameter.getValue() - parameter.getDefaultValue()) < closeEnough)
    {
        value = defaultValue;
        return {};
    }

    juce::String text;
    for (int extraDigits = 0; extraDigits < 4; ++extraDigits)
    {
        text  = toFloatText (parameter.convertFrom0to1 (parameter.getValue()), extraDigits);
        value = text.getFloatValue();
        if (std::abs (parameter.convertTo0to1 (value) - parameter.getValue()) < closeEnough)
            break;
    }
    return text;
}

juce::StringArray PresetTool::getParameterOrder()
{
    juce::StringArray order;
    for (const auto& line : getLines())
        order.addArray (line);
    return order;
}

juce::String PresetTool::createEntry (NorthlightProcessor& processor, const juce::String& name, const juce::String& category)
{
    juce::StringArray lines;
    for (const auto& ids : getLines())
    {
        juce::StringArray values;
        for (const auto& id : ids)
        {
            float value = 0.0f;
            const auto text = getValueText (*processor.apvts.getParameter (id), value);
            if (text.isNotEmpty())
                values.add ("{ " + id + ", " + text + " }");
        }

        if (! values.isEmpty())
            lines.add (values.joinIntoString (", "));
    }

    const auto start = ("        { \"" + name.replace ("\\", "\\\\").replace ("\"", "\\\"") + "\", "
                        + (category.isEmpty() ? juce::String ("Cat::/* category */") : "Cat::" + category) + ", ").paddedRight (' ', 40);
    if (lines.isEmpty())
        return start + "{} },\n";

    return start + "{ " + lines.joinIntoString (",\n" + juce::String::repeatedString (" ", start.length() + 2)) + " } },\n";
}

int PresetTool::run (const juce::StringArray& args)
{
    juce::StringArray categories;
    for (const auto& category : getCategories())
        categories.add (juce::String (category.name).fromFirstOccurrenceOf ("::", false, false));

    if (args.isEmpty() || args.size() > 2)
    {
        std::cerr << "usage: --preset-to-cpp <saved preset name|preset file|factory preset name> [category]\n"
                     "categories: " << categories.joinIntoString (", ") << std::endl;
        return 2;
    }

    if (args.size() == 2 && ! categories.contains (args[1]))
    {
        std::cerr << "no category " << args[1] << ". Categories: " << categories.joinIntoString (", ") << std::endl;
        return 2;
    }

    NorthlightProcessor processor;
    const auto preset = PresetLoader::load (processor, args[0]);
    if (! preset.loaded)
    {
        std::cerr << preset.source << std::endl;
        return 2;
    }

    // Notes go to stderr, so the entry can be sent to a file by itself
    std::cerr << "from " << preset.source << std::endl;
    if (! preset.name.containsOnly (juce::String (juce::CharPointer_ASCII ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 +-&'.,()#!/_"))))
        std::cerr << "note: factory preset names can only have plain letters (A-Z), so change the name" << std::endl;

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        if (processor.getProgramName (i) == preset.name && preset.source != "factory preset")
            std::cerr << "note: there already is a factory preset called " << preset.name << std::endl;

    std::cout << createEntry (processor, preset.name, args[1]) << std::flush;
    return 0;
}
