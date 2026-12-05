#include "PresetManager.h"

namespace
{
    struct FactoryPreset
    {
        const char* name;
        std::map<juce::String, float> values;   // real values (seconds, Hz, 0..1, ...); unlisted = default
    };

    // Waveform: 0 = Sine, 1 = Saw, 2 = Square. Times in seconds, sustain 0..1, env amount in octaves.
    const std::vector<FactoryPreset>& getFactoryPresets()
    {
        static const std::vector<FactoryPreset> presets
        {
            { "Init", {} },

            // Second saw slightly detuned: thicker pluck
            { "Plucky Bass", { { "wave", 1.0f }, { "osc2Wave", 1.0f }, { "osc2Detune", 6.0f }, { "osc2Mix", 0.35f },
                               { "attack", 0.002f }, { "decay", 0.4f }, { "sustain", 0.6f }, { "release", 0.08f },
                               { "cutoff", 250.0f }, { "resonance", 1.8f }, { "filterEnvAmount", 4.0f },
                               { "filterAttack", 0.001f }, { "filterDecay", 0.18f }, { "filterSustain", 0.0f }, { "filterRelease", 0.1f },
                               { "gain", -14.0f } } },

            // Deliberately one saw, like the classic acid bass line synth
            { "Acid Bass",   { { "wave", 1.0f },
                               { "attack", 0.002f }, { "decay", 0.3f }, { "sustain", 0.7f }, { "release", 0.06f },
                               { "cutoff", 180.0f }, { "resonance", 3.8f }, { "filterEnvAmount", 4.5f },
                               { "filterAttack", 0.001f }, { "filterDecay", 0.3f }, { "filterSustain", 0.0f }, { "filterRelease", 0.1f } } },

            // Sine + a quiet triangle an octave up, so the bass is audible on small speakers too
            { "Sub Bass",    { { "wave", 0.0f }, { "osc2Wave", 3.0f }, { "osc2Octave", 1.0f }, { "osc2Detune", 0.0f }, { "osc2Mix", 0.2f },
                               { "attack", 0.005f }, { "decay", 0.2f }, { "sustain", 1.0f }, { "release", 0.15f },
                               { "cutoff", 2000.0f }, { "resonance", 0.707f } } },

            // Two detuned saws, and a very slow LFO that keeps the filter gently moving
            { "Soft Pad",    { { "wave", 1.0f }, { "osc2Wave", 1.0f }, { "osc2Detune", 8.0f }, { "osc2Mix", 0.5f },
                               { "attack", 0.8f }, { "decay", 1.0f }, { "sustain", 0.8f }, { "release", 1.5f },
                               { "cutoff", 600.0f }, { "resonance", 0.9f }, { "filterEnvAmount", 2.0f },
                               { "filterAttack", 1.5f }, { "filterDecay", 2.0f }, { "filterSustain", 0.5f }, { "filterRelease", 1.5f },
                               { "lfoShape", 0.0f }, { "lfoTarget", 0.0f }, { "lfoRate", 0.25f }, { "lfoDepth", 0.15f },
                               { "vibRate", 4.5f }, { "gain", -15.0f } } },

            // Square with a quiet saw an octave up for extra bite
            { "Bright Lead", { { "wave", 2.0f }, { "osc2Wave", 1.0f }, { "osc2Octave", 1.0f }, { "osc2Detune", 3.0f }, { "osc2Mix", 0.25f },
                               { "attack", 0.005f }, { "decay", 0.2f }, { "sustain", 0.9f }, { "release", 0.2f },
                               { "cutoff", 2500.0f }, { "resonance", 1.2f }, { "filterEnvAmount", 1.5f },
                               { "filterAttack", 0.001f }, { "filterDecay", 0.4f }, { "filterSustain", 0.4f }, { "filterRelease", 0.2f },
                               { "vibRate", 5.5f }, { "gain", -14.0f } } },

            // Filter sweeps down; a square an octave below keeps body as it closes
            { "Downsweep",   { { "wave", 1.0f }, { "osc2Wave", 2.0f }, { "osc2Octave", -1.0f }, { "osc2Detune", 0.0f }, { "osc2Mix", 0.3f },
                               { "attack", 0.005f }, { "decay", 1.5f }, { "sustain", 0.5f }, { "release", 0.4f },
                               { "cutoff", 4000.0f }, { "resonance", 2.5f }, { "filterEnvAmount", -3.0f },
                               { "filterAttack", 0.001f }, { "filterDecay", 1.5f }, { "filterSustain", 0.0f }, { "filterRelease", 0.4f } } },

            // Triangle on its own: soft and hollow. Push the mod wheel up for vibrato.
            // (Breathy Flute further down is the two-oscillator version.)
            { "Flute",       { { "wave", 3.0f },
                               { "attack", 0.08f }, { "decay", 0.3f }, { "sustain", 0.85f }, { "release", 0.25f },
                               { "cutoff", 3000.0f }, { "resonance", 0.707f }, { "vibRate", 5.0f } } },

            // Narrow pulse: thin, nasal, 8-bit style. A slow LFO nudges the width for a little movement.
            { "Chip Lead",   { { "wave", 4.0f }, { "pulseWidth", 0.125f },
                               { "attack", 0.002f }, { "decay", 0.1f }, { "sustain", 0.8f }, { "release", 0.05f },
                               { "cutoff", 12000.0f }, { "resonance", 0.707f },
                               { "lfoShape", 1.0f }, { "lfoTarget", 3.0f }, { "lfoRate", 0.4f }, { "lfoDepth", 0.2f },
                               { "gain", -15.0f } } },

            // Noise: short burst, no pitch
            { "Shaker",      { { "wave", 5.0f },
                               { "attack", 0.001f }, { "decay", 0.09f }, { "sustain", 0.0f }, { "release", 0.07f },
                               { "cutoff", 7000.0f }, { "resonance", 0.8f } } },

            // Noise through a slowly opening resonant filter; a slow LFO adds gusts
            { "Wind Sweep",  { { "wave", 5.0f },
                               { "attack", 1.5f }, { "decay", 1.0f }, { "sustain", 1.0f }, { "release", 2.0f },
                               { "cutoff", 500.0f }, { "resonance", 3.5f }, { "filterEnvAmount", 2.5f },
                               { "filterAttack", 3.0f }, { "filterDecay", 3.0f }, { "filterSustain", 0.2f }, { "filterRelease", 2.0f },
                               { "lfoShape", 0.0f }, { "lfoTarget", 0.0f }, { "lfoRate", 0.2f }, { "lfoDepth", 0.3f },
                               { "gain", -10.0f } } },

            // ---- Two oscillators ----

            // Two saws a few cents apart: they drift in and out of phase, which sounds wide
            { "Supersaw Lead",  { { "wave", 1.0f }, { "osc2Wave", 1.0f }, { "osc2Detune", 12.0f }, { "osc2Mix", 0.5f },
                                  { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.85f }, { "release", 0.3f },
                                  { "cutoff", 6000.0f }, { "resonance", 0.9f }, { "filterEnvAmount", 1.0f },
                                  { "filterAttack", 0.001f }, { "filterDecay", 0.5f }, { "filterSustain", 0.5f }, { "filterRelease", 0.3f },
                                  { "vibRate", 5.5f }, { "gain", -15.0f } } },

            // Square an octave below the saw adds weight underneath
            { "Fat Bass",       { { "wave", 1.0f }, { "osc2Wave", 2.0f }, { "osc2Octave", -1.0f }, { "osc2Detune", 5.0f }, { "osc2Mix", 0.45f },
                                  { "attack", 0.002f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.08f },
                                  { "cutoff", 300.0f }, { "resonance", 1.5f }, { "filterEnvAmount", 3.5f },
                                  { "filterAttack", 0.001f }, { "filterDecay", 0.25f }, { "filterSustain", 0.1f }, { "filterRelease", 0.1f } } },

            // Osc 2 a fifth up (7 semitones): every key plays a power chord. Slow LFO breathes the filter.
            { "Fifths Pad",     { { "wave", 1.0f }, { "osc2Wave", 1.0f }, { "osc2Semi", 7.0f }, { "osc2Detune", 4.0f }, { "osc2Mix", 0.5f },
                                  { "attack", 0.6f }, { "decay", 1.0f }, { "sustain", 0.8f }, { "release", 1.5f },
                                  { "cutoff", 700.0f }, { "resonance", 0.9f }, { "filterEnvAmount", 2.0f },
                                  { "filterAttack", 1.2f }, { "filterDecay", 2.0f }, { "filterSustain", 0.5f }, { "filterRelease", 1.5f },
                                  { "lfoShape", 1.0f }, { "lfoTarget", 0.0f }, { "lfoRate", 0.15f }, { "lfoDepth", 0.2f },
                                  { "gain", -15.0f } } },

            // A little noise under a triangle sounds like breath
            { "Breathy Flute",  { { "wave", 3.0f }, { "osc2Wave", 5.0f }, { "osc2Mix", 0.15f },
                                  { "attack", 0.08f }, { "decay", 0.3f }, { "sustain", 0.85f }, { "release", 0.25f },
                                  { "cutoff", 3500.0f }, { "resonance", 0.707f }, { "vibRate", 5.0f } } },

            // Sine plus a square an octave up, no filter movement: simple organ
            // (Tremolo Organ further down adds an LFO on volume)
            { "Organ",          { { "wave", 0.0f }, { "osc2Wave", 2.0f }, { "osc2Octave", 1.0f }, { "osc2Detune", 0.0f }, { "osc2Mix", 0.35f },
                                  { "attack", 0.005f }, { "decay", 0.1f }, { "sustain", 1.0f }, { "release", 0.08f },
                                  { "cutoff", 4000.0f }, { "resonance", 0.707f }, { "gain", -14.0f } } },

            // Narrow pulse (thin, reedy) + wider detuned pulse (fuller): the two drift
            // against each other. Fixed widths on purpose: PWM Strings is the LFO-swept version.
            { "Pulse Pad",      { { "wave", 4.0f }, { "pulseWidth", 0.15f },
                                  { "osc2Wave", 4.0f }, { "osc2PulseWidth", 0.4f }, { "osc2Detune", 9.0f }, { "osc2Mix", 0.5f },
                                  { "attack", 0.3f }, { "decay", 0.8f }, { "sustain", 0.8f }, { "release", 1.0f },
                                  { "cutoff", 1500.0f }, { "resonance", 1.0f }, { "filterEnvAmount", 1.5f },
                                  { "filterAttack", 0.6f }, { "filterDecay", 1.5f }, { "filterSustain", 0.4f }, { "filterRelease", 1.0f },
                                  { "vibRate", 4.5f }, { "gain", -14.0f } } },

            // ---- LFO ----  (shape: 0 Sine, 1 Triangle, 2 Saw, 3 Square, 4 Random;
            //                 target: 0 Cutoff, 1 Pitch, 2 Volume, 3 Pulse Width)

            // LFO opens and closes a resonant filter: the classic wobble
            { "Wobble Bass",    { { "wave", 1.0f }, { "osc2Wave", 2.0f }, { "osc2Octave", -1.0f }, { "osc2Detune", 0.0f }, { "osc2Mix", 0.4f },
                                  { "attack", 0.002f }, { "decay", 0.3f }, { "sustain", 1.0f }, { "release", 0.1f },
                                  { "cutoff", 220.0f }, { "resonance", 2.5f },
                                  { "lfoShape", 0.0f }, { "lfoTarget", 0.0f }, { "lfoRate", 3.0f }, { "lfoDepth", 0.8f },
                                  { "gain", -14.0f } } },

            // LFO on volume: organ with a rotary-speaker-like tremolo
            { "Tremolo Organ",  { { "wave", 0.0f }, { "osc2Wave", 2.0f }, { "osc2Octave", 1.0f }, { "osc2Detune", 0.0f }, { "osc2Mix", 0.35f },
                                  { "attack", 0.005f }, { "decay", 0.1f }, { "sustain", 1.0f }, { "release", 0.08f },
                                  { "cutoff", 4000.0f }, { "resonance", 0.707f },
                                  { "lfoShape", 0.0f }, { "lfoTarget", 2.0f }, { "lfoRate", 6.0f }, { "lfoDepth", 0.5f },
                                  { "gain", -14.0f } } },

            // LFO sweeps both pulse widths slowly: the classic PWM string pad
            { "PWM Strings",    { { "wave", 4.0f }, { "pulseWidth", 0.5f },
                                  { "osc2Wave", 4.0f }, { "osc2PulseWidth", 0.5f }, { "osc2Detune", 6.0f }, { "osc2Mix", 0.5f },
                                  { "attack", 0.5f }, { "decay", 1.0f }, { "sustain", 0.85f }, { "release", 1.2f },
                                  { "cutoff", 2500.0f }, { "resonance", 0.8f },
                                  { "lfoShape", 1.0f }, { "lfoTarget", 3.0f }, { "lfoRate", 0.6f }, { "lfoDepth", 0.8f },
                                  { "gain", -14.0f } } },

            // Random LFO on a resonant filter: a new filter step every cycle (sample & hold)
            { "Random Bleeps",  { { "wave", 1.0f },
                                  { "attack", 0.002f }, { "decay", 0.3f }, { "sustain", 0.9f }, { "release", 0.2f },
                                  { "cutoff", 900.0f }, { "resonance", 3.0f },
                                  { "lfoShape", 4.0f }, { "lfoTarget", 0.0f }, { "lfoRate", 8.0f }, { "lfoDepth", 0.6f },
                                  { "gain", -15.0f } } },
        };

        return presets;
    }
}

//==============================================================================
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    copyPresetsFromOldName();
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

void PresetManager::loadNextPreset()
{
    if (getNumPresets() > 0)
        loadPreset ((getCurrentPresetIndex() + 1) % getNumPresets());
}

void PresetManager::loadPreviousPreset()
{
    if (getNumPresets() > 0)
    {
        const auto current = getCurrentPresetIndex();
        loadPreset (current <= 0 ? getNumPresets() - 1 : current - 1);
    }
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

juce::File PresetManager::getUserPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Northlight")
               .getChildFile ("Presets");
}

// The synth used to be called "Simple Synth". Copy user presets from the old folder
// (only ones not already in the new folder; the old folder is left untouched).
void PresetManager::copyPresetsFromOldName()
{
    const auto oldFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                               .getChildFile ("Simple Synth")
                               .getChildFile ("Presets");
    if (! oldFolder.isDirectory())
        return;

    const auto newFolder = getUserPresetFolder();
    if (! newFolder.createDirectory())
        return;

    for (const auto& file : oldFolder.findChildFiles (juce::File::findFiles, false, "*" + fileExtension))
    {
        const auto target = newFolder.getChildFile (file.getFileName());
        if (! target.exists())
            file.copyFileTo (target);
    }
}
