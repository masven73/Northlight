#include "PluginEditor.h"

namespace
{
    constexpr int margin       = 12;
    constexpr int gap          = 10;
    constexpr int pad          = 10;
    constexpr int headerH      = 44;
    constexpr int titleH       = 22;
    constexpr int sectionH     = 150;
    constexpr int knobW        = 84;
    constexpr int keyboardH    = 90;
    constexpr int wheelW       = 30;
    constexpr int wheelLabelH  = 16;

    constexpr int lowestKey    = 36;   // C2
    constexpr int highestKey   = 96;   // C7
    constexpr int numWhiteKeys = 36;

    constexpr int sectionWidth (int numKnobs) { return numKnobs * knobW + 2 * pad; }

    // Two rows of sections:
    //   Osc 1 (picture + Width) | Osc 2 (picture + Width + 4) | Amp Envelope (4)
    //   Filter (3) | Filter Envelope (4) | LFO (menus + 2) | Wheels (2) | Output (1)
    // The longer row sets the width; the last section of each row takes what's left.
    constexpr int oscW = sectionWidth (2);   // waveform picture/menu + Width knob
    constexpr int lfoW = sectionWidth (3);   // shape/target menus + Rate + Depth
    constexpr int topRowW    = oscW + sectionWidth (6) + sectionWidth (4) + 2 * gap;
    constexpr int bottomRowW = sectionWidth (3) + sectionWidth (4) + lfoW + sectionWidth (2) + sectionWidth (1) + 4 * gap;
    constexpr int rowW = juce::jmax (topRowW, bottomRowW);

    constexpr int editorW = 2 * margin + rowW;
    constexpr int editorH = headerH + margin + 2 * sectionH + 2 * gap + keyboardH + margin;
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, knobW, 18);
    addAndMakeVisible (slider);

    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (13.0f)));
    addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);

    // Double-click resets to the default value
    if (auto* param = state.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (18));
    slider.setBounds (r);
}

//==============================================================================
Wheel::Wheel (bool springsBackToCentre)
    : centred (springsBackToCentre)
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    setSliderSnapsToMousePosition (false);   // drag like a wheel, don't jump to the click
    setMouseClickGrabsKeyboardFocus (false); // keep focus on the keyboard (computer-key playing)

    // MIDI units, so the values can be sent as-is
    if (centred)
    {
        setRange (0.0, 16383.0, 1.0);
        setValue (8192.0, juce::dontSendNotification);
    }
    else
    {
        setRange (0.0, 127.0, 1.0);
        setDoubleClickReturnValue (true, 0.0);
    }
}

void Wheel::stoppedDragging()
{
    if (centred)
        setValue (8192.0, juce::sendNotificationSync);
}

void Wheel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Theme::background);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (Theme::outline);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    const auto inner  = r.reduced (3.0f);
    const auto thumbH = 8.0f;
    const auto travel = inner.getHeight() - thumbH;
    const auto pos    = (float) valueToProportionOfLength (getValue());   // 0 = bottom, 1 = top
    const auto thumbY = inner.getBottom() - thumbH - pos * travel;
    const auto thumbC = thumbY + thumbH * 0.5f;

    // Fill from the resting position (centre or bottom) to the thumb
    const auto restY = centred ? inner.getBottom() - thumbH * 0.5f - 0.5f * travel
                               : inner.getBottom();
    g.setColour (Theme::accent.withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (inner.getX(), juce::jmin (restY, thumbC),
                                                            inner.getRight(), juce::jmax (restY, thumbC)));

    if (centred)
    {
        g.setColour (Theme::dimText.withAlpha (0.6f));
        g.fillRect (inner.getX(), restY - 0.5f, inner.getWidth(), 1.0f);
    }

    g.setColour (Theme::accent);
    g.fillRoundedRectangle (inner.getX(), thumbY, inner.getWidth(), thumbH, 2.0f);
}

//==============================================================================
SimpleSynthEditor::SimpleSynthEditor (SimpleSynthProcessor& p)
    : AudioProcessorEditor (p),
      synthProcessor (p),
      pulseWidthKnob (p.apvts, "pulseWidth", "Width"),
      osc2PulseWidthKnob (p.apvts, "osc2PulseWidth", "Width"),
      osc2Octave (p.apvts, "osc2Octave", "Octave"),
      osc2Semi   (p.apvts, "osc2Semi",   "Semi"),
      osc2Detune (p.apvts, "osc2Detune", "Detune"),
      osc2Mix    (p.apvts, "osc2Mix",    "Mix"),
      attack   (p.apvts, "attack",    "Attack"),
      decay     (p.apvts, "decay",     "Decay"),
      sustain   (p.apvts, "sustain",   "Sustain"),
      release   (p.apvts, "release",   "Release"),
      cutoff    (p.apvts, "cutoff",    "Cutoff"),
      resonance (p.apvts, "resonance", "Resonance"),
      filterEnvAmount (p.apvts, "filterEnvAmount", "Env Amount"),
      filterAttack    (p.apvts, "filterAttack",    "Attack"),
      filterDecay     (p.apvts, "filterDecay",     "Decay"),
      filterSustain   (p.apvts, "filterSustain",   "Sustain"),
      filterRelease   (p.apvts, "filterRelease",   "Release"),
      lfoRateKnob     (p.apvts, "lfoRate",         "Rate"),
      lfoDepthKnob    (p.apvts, "lfoDepth",        "Depth"),
      bendRange (p.apvts, "bendRange", "Bend"),
      vibRate   (p.apvts, "vibRate",   "Vib Rate"),
      gain      (p.apvts, "gain",      "Gain"),
      keyboard  (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      isStandalone (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
{
    // Preset bar. None of it takes keyboard focus, so the computer keyboard keeps playing notes.
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.setTextWhenNothingSelected ("(no preset)");
    presetBox.onChange = [this]
    {
        if (const auto id = presetBox.getSelectedId(); id > 0)
        {
            synthProcessor.presetManager.loadPreset (id - 1);
            refreshPresetBox();
        }
    };

    prevPresetButton.onClick   = [this] { synthProcessor.presetManager.loadPreviousPreset(); refreshPresetBox(); };
    nextPresetButton.onClick   = [this] { synthProcessor.presetManager.loadNextPreset();     refreshPresetBox(); };
    savePresetButton.onClick   = [this] { savePresetClicked(); };
    deletePresetButton.onClick = [this] { deletePresetClicked(); };

    prevPresetButton.setTooltip ("Previous preset");
    nextPresetButton.setTooltip ("Next preset");
    savePresetButton.setTooltip ("Save the current settings as a user preset");
    deletePresetButton.setTooltip ("Delete the selected user preset");

    for (juce::Component* c : { (juce::Component*) &presetBox, (juce::Component*) &prevPresetButton, (juce::Component*) &nextPresetButton,
                                (juce::Component*) &savePresetButton, (juce::Component*) &deletePresetButton })
    {
        c->setWantsKeyboardFocus (false);
        c->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (c);
    }

    refreshPresetBox();

    // Waveform: choices are taken from the parameter so they always match
    if (auto* wave = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("wave")))
        waveBox.addItemList (wave->choices, 1);

    waveBox.setJustificationType (juce::Justification::centred);
    waveBox.onChange = [this] { updateWaveControls(); repaint (waveDisplay); };
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "wave", waveBox);
    addAndMakeVisible (waveBox);

    if (auto* wave2 = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("osc2Wave")))
        osc2WaveBox.addItemList (wave2->choices, 1);

    osc2WaveBox.setJustificationType (juce::Justification::centred);
    osc2WaveBox.onChange = [this] { updateWaveControls(); repaint (osc2Display); };
    osc2WaveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "osc2Wave", osc2WaveBox);
    addAndMakeVisible (osc2WaveBox);

    pulseWidthParam     = p.apvts.getRawParameterValue ("pulseWidth");
    osc2PulseWidthParam = p.apvts.getRawParameterValue ("osc2PulseWidth");
    addAndMakeVisible (pulseWidthKnob);
    addAndMakeVisible (osc2PulseWidthKnob);
    updateWaveControls();

    // LFO menus: choices come from the parameters
    for (auto [box, paramID] : { std::pair { &lfoShapeBox, "lfoShape" }, std::pair { &lfoTargetBox, "lfoTarget" } })
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (paramID)))
            box->addItemList (choice->choices, 1);

        box->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (box);
    }

    lfoShapeAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "lfoShape",  lfoShapeBox);
    lfoTargetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "lfoTarget", lfoTargetBox);

    for (auto* knob : { &lfoRateKnob, &lfoDepthKnob, &osc2Octave, &osc2Semi, &osc2Detune, &osc2Mix, &attack, &decay, &sustain, &release, &cutoff, &resonance, &filterEnvAmount,
                        &filterAttack, &filterDecay, &filterSustain, &filterRelease, &bendRange, &vibRate, &gain })
        addAndMakeVisible (knob);

    // Pitch and mod wheels
    pitchWheel.setValue (p.getPitchWheel(), juce::dontSendNotification);
    modWheel.setValue (p.getModWheel(), juce::dontSendNotification);
    pitchWheel.onValueChange = [this] { synthProcessor.setPitchWheelFromUI ((int) pitchWheel.getValue()); };
    modWheel.onValueChange   = [this] { synthProcessor.setModWheelFromUI   ((int) modWheel.getValue()); };
    pitchWheel.setTooltip ("Pitch bend (range: Bend knob)");
    modWheel.setTooltip ("Vibrato amount (speed: Vib Rate knob)");
    addAndMakeVisible (pitchWheel);
    addAndMakeVisible (modWheel);

    // Keyboard
    using KB = juce::MidiKeyboardComponent;
    keyboard.setAvailableRange (lowestKey, highestKey);
    keyboard.setOctaveForMiddleC (4);   // MIDI 60 = C4, as in most DAWs
    keyboard.setScrollButtonsVisible (false);
    keyboard.setColour (KB::whiteNoteColourId,            juce::Colour (0xffd9dde3));
    keyboard.setColour (KB::blackNoteColourId,            Theme::background);
    keyboard.setColour (KB::keySeparatorLineColourId,     Theme::dimText.withAlpha (0.6f));
    keyboard.setColour (KB::keyDownOverlayColourId,       Theme::accent);
    keyboard.setColour (KB::mouseOverKeyOverlayColourId,  Theme::accent.withAlpha (0.3f));
    keyboard.setColour (KB::shadowColourId,               juce::Colours::transparentBlack);
    addAndMakeVisible (keyboard);

    // Set after all children are added, so the knobs' text boxes also get the theme colours
    setLookAndFeel (&lookAndFeel);

    setSize (editorW, editorH);

    // Standalone app: give the keyboard focus so the computer keyboard plays notes.
    // Not done in a DAW, where it would steal the host's keyboard shortcuts.
    if (isStandalone)
        focusCountdown = 12;   // ~400 ms at 30 Hz

    startTimerHz (30);
}

SimpleSynthEditor::~SimpleSynthEditor()
{
    setLookAndFeel (nullptr);
}

void SimpleSynthEditor::timerCallback()
{
    if (focusCountdown > 0 && --focusCountdown == 0)
        keyboard.grabKeyboardFocus();

    // Waveform or pulse width changed (also from the host or a preset): update the picture
    updateWaveControls();
    if (pulseWidthKnob.isEnabled() && pulseWidthParam->load() != shownPulseWidth)
    {
        shownPulseWidth = pulseWidthParam->load();
        repaint (waveDisplay);
    }

    if (osc2PulseWidthKnob.isEnabled() && osc2PulseWidthParam->load() != shownOsc2PulseWidth)
    {
        shownOsc2PulseWidth = osc2PulseWidthParam->load();
        repaint (osc2Display);
    }

    // The host can change the preset too (program change, loading a project)
    if (synthProcessor.presetManager.getCurrentPresetName() != shownPresetName)
        refreshPresetBox();

    // Follow wheels moved on a hardware MIDI controller (but not while dragged on screen)
    if (! pitchWheel.isMouseButtonDown())
        pitchWheel.setValue (synthProcessor.getPitchWheel(), juce::dontSendNotification);

    if (! modWheel.isMouseButtonDown())
        modWheel.setValue (synthProcessor.getModWheel(), juce::dontSendNotification);
}

//==============================================================================
// Presets

void SimpleSynthEditor::refreshPresetBox()
{
    auto& presets = synthProcessor.presetManager;

    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("Factory");

    for (int i = 0; i < presets.getNumPresets(); ++i)
    {
        if (i == presets.getNumFactoryPresets())
            presetBox.addSectionHeading ("User");

        presetBox.addItem (presets.getPresetName (i), i + 1);   // item ID = index + 1
    }

    const auto current = presets.getCurrentPresetIndex();
    if (current >= 0)
        presetBox.setSelectedId (current + 1, juce::dontSendNotification);

    deletePresetButton.setEnabled (current >= 0 && ! presets.isFactoryPreset (current));
    shownPresetName = presets.getCurrentPresetName();
}

void SimpleSynthEditor::savePresetClicked()
{
    auto& presets = synthProcessor.presetManager;

    // Suggest the current name for user presets (to overwrite), nothing for factory ones
    const auto current = presets.getCurrentPresetIndex();
    const auto suggestion = current >= 0 && ! presets.isFactoryPreset (current) ? presets.getCurrentPresetName() : juce::String();

    nameDialog = std::make_unique<juce::AlertWindow> ("Save Preset", "Name:", juce::MessageBoxIconType::NoIcon, this);
    nameDialog->addTextEditor ("name", suggestion);
    nameDialog->addButton ("Save",   1, juce::KeyPress (juce::KeyPress::returnKey));
    nameDialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    nameDialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safeThis = SafePointer<SimpleSynthEditor> (this)] (int result)
        {
            if (safeThis == nullptr)
                return;

            const auto name = safeThis->nameDialog->getTextEditorContents ("name").trim();
            safeThis->nameDialog.reset();

            if (result == 1 && name.isNotEmpty())
                safeThis->savePreset (name);
            else
                safeThis->restoreKeyboardFocus();
        }));
}

void SimpleSynthEditor::savePreset (const juce::String& name)
{
    auto& presets = synthProcessor.presetManager;
    const auto existing = presets.findPreset (juce::File::createLegalFileName (name));

    auto showError = [this] (const juce::String& message)
    {
        messageBox = juce::AlertWindow::showScopedAsync (juce::MessageBoxOptions()
                                                             .withIconType (juce::MessageBoxIconType::WarningIcon)
                                                             .withTitle ("Save Preset")
                                                             .withMessage (message)
                                                             .withButton ("OK", 0)
                                                             .withAssociatedComponent (this),
                                                         [this] (int) { restoreKeyboardFocus(); });
    };

    auto save = [this, name, showError]
    {
        if (synthProcessor.presetManager.saveUserPreset (name))
        {
            refreshPresetBox();
            restoreKeyboardFocus();
        }
        else
        {
            showError ("Could not save the preset to\n" + PresetManager::getUserPresetFolder().getFullPathName());
        }
    };

    if (existing < 0)
    {
        save();
    }
    else if (presets.isFactoryPreset (existing))
    {
        showError ("\"" + name + "\" is a factory preset. Please choose another name.");
    }
    else
    {
        messageBox = juce::AlertWindow::showScopedAsync (juce::MessageBoxOptions()
                                                             .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                             .withTitle ("Save Preset")
                                                             .withMessage ("\"" + name + "\" already exists. Replace it?")
                                                             .withButton ("Replace", 1)
                                                             .withButton ("Cancel", 0)
                                                             .withAssociatedComponent (this),
                                                         [this, save] (int result)
                                                         {
                                                             if (result == 1) save();
                                                             else             restoreKeyboardFocus();
                                                         });
    }
}

void SimpleSynthEditor::deletePresetClicked()
{
    const auto index = synthProcessor.presetManager.getCurrentPresetIndex();
    if (index < 0 || synthProcessor.presetManager.isFactoryPreset (index))
        return;

    const auto name = synthProcessor.presetManager.getPresetName (index);

    messageBox = juce::AlertWindow::showScopedAsync (juce::MessageBoxOptions()
                                                         .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                         .withTitle ("Delete Preset")
                                                         .withMessage ("Delete \"" + name + "\"? This can't be undone.")
                                                         .withButton ("Delete", 1)
                                                         .withButton ("Cancel", 0)
                                                         .withAssociatedComponent (this),
                                                     [this, index] (int result)
                                                     {
                                                         if (result == 1)
                                                         {
                                                             synthProcessor.presetManager.deleteUserPreset (index);
                                                             refreshPresetBox();
                                                         }
                                                         restoreKeyboardFocus();
                                                     });
}

// Each Width knob only does something when its oscillator plays Pulse: dim it otherwise
void SimpleSynthEditor::updateWaveControls()
{
    auto update = [] (Knob& knob, bool isPulse)
    {
        if (knob.isEnabled() != isPulse)
        {
            knob.setEnabled (isPulse);
            knob.setAlpha (isPulse ? 1.0f : 0.35f);
        }
    };

    update (pulseWidthKnob,     waveBox.getSelectedItemIndex()     == pulseWaveIndex);
    update (osc2PulseWidthKnob, osc2WaveBox.getSelectedItemIndex() == pulseWaveIndex);
}

void SimpleSynthEditor::restoreKeyboardFocus()
{
    if (isStandalone)
        keyboard.grabKeyboardFocus();
}

//==============================================================================
void SimpleSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    // Header bar
    auto headerArea = getLocalBounds().removeFromTop (headerH);
    g.setColour (Theme::header);
    g.fillRect (headerArea);
    g.setColour (Theme::outline);
    g.fillRect (headerArea.removeFromBottom (1));

    auto titleArea = headerArea.reduced (margin + 4, 0);
    g.setColour (Theme::accent);
    g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    g.drawText ("SIMPLE SYNTH", titleArea, juce::Justification::centredLeft);
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("v" JucePlugin_VersionString, titleArea, juce::Justification::centredRight);

    drawSection (g, oscArea,       "Osc 1");
    drawSection (g, osc2Area,      "Osc 2");
    drawSection (g, envArea,       "Amp Envelope");
    drawSection (g, filterArea,    "Filter");
    drawSection (g, filterEnvArea, "Filter Envelope");
    drawSection (g, lfoArea,       "LFO");
    drawSection (g, wheelsArea,    "Wheels");
    drawSection (g, outArea,       "Output");

    // Labels above the LFO menus (same style as the knob names)
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("Shape",  lfoShapeLabel,  juce::Justification::centred);
    g.drawText ("Target", lfoTargetLabel, juce::Justification::centred);

    drawWaveform (g, waveDisplay, waveBox.getSelectedItemIndex(),     pulseWidthParam->load());
    drawWaveform (g, osc2Display, osc2WaveBox.getSelectedItemIndex(), osc2PulseWidthParam->load());

    // Wheel labels
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    for (auto [wheel, name] : { std::pair { &pitchWheel, "PITCH" }, std::pair { &modWheel, "MOD" } })
        g.drawText (name, wheel->getBounds().withY (wheel->getBottom()).withHeight (wheelLabelH).expanded (gap / 2, 0),
                    juce::Justification::centredBottom);
}

void SimpleSynthEditor::drawSection (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title) const
{
    const auto r = area.toFloat();
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Theme::outline);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    auto titleArea = area.reduced (pad, 0).withTop (area.getY() + 6).withHeight (titleH - 6);
    g.setColour (Theme::accent);
    g.fillEllipse (titleArea.removeFromLeft (6).withSizeKeepingCentre (6, 6).toFloat());
    titleArea.removeFromLeft (6);
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText (title.toUpperCase(), titleArea, juce::Justification::centredLeft);
}

void SimpleSynthEditor::drawWaveform (juce::Graphics& g, juce::Rectangle<int> area, int waveform, float width) const
{
    const auto r = area.toFloat();
    g.setColour (Theme::background);
    g.fillRoundedRectangle (r, 6.0f);

    // Two cycles of the given waveform (same order as the "wave" parameter)
    const int numPoints = 200;
    const auto midY = r.getCentreY();
    const auto amp  = r.getHeight() * 0.35f;

    juce::Random noise (12345);   // fixed seed: the same "noise" every repaint

    juce::Path path;
    for (int i = 0; i <= numPoints; ++i)
    {
        const auto t     = (float) i / (float) numPoints;
        const auto phase = std::fmod (t * 2.0f, 1.0f);

        float v = 0.0f;
        switch (waveform)
        {
            case 0:  v = std::sin (juce::MathConstants<float>::twoPi * phase);           break;   // Sine
            case 1:  v = 2.0f * phase - 1.0f;                                            break;   // Saw
            case 2:  v = phase < 0.5f ? 1.0f : -1.0f;                                    break;   // Square
            case 3:  v = 4.0f * std::abs (std::fmod (phase + 0.75f, 1.0f) - 0.5f) - 1.0f; break;   // Triangle
            case 4:  v = phase < width ? 1.0f : -1.0f;                                   break;   // Pulse
            default: v = noise.nextFloat() * 2.0f - 1.0f;                                break;   // Noise
        }

        const juce::Point<float> pt (r.getX() + 8.0f + t * (r.getWidth() - 16.0f), midY - v * amp);
        if (i == 0) path.startNewSubPath (pt);
        else        path.lineTo (pt);
    }

    g.setColour (Theme::accent.withAlpha (0.2f));
    g.strokePath (path, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (Theme::accent);
    g.strokePath (path, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

//==============================================================================
void SimpleSynthEditor::resized()
{
    // Preset bar, centred in the header: [<] [ preset menu ] [>]  [Save] [Delete]
    {
        constexpr int barH = 26, arrowW = 28, boxW = 200, buttonW = 62, spacing = 6;
        constexpr int barW = arrowW + spacing + boxW + spacing + arrowW + 3 * spacing + buttonW + spacing + buttonW;

        auto bar = juce::Rectangle<int> (barW, barH).withCentre ({ getWidth() / 2, headerH / 2 });
        prevPresetButton.setBounds   (bar.removeFromLeft (arrowW));  bar.removeFromLeft (spacing);
        presetBox.setBounds          (bar.removeFromLeft (boxW));    bar.removeFromLeft (spacing);
        nextPresetButton.setBounds   (bar.removeFromLeft (arrowW));  bar.removeFromLeft (3 * spacing);
        savePresetButton.setBounds   (bar.removeFromLeft (buttonW)); bar.removeFromLeft (spacing);
        deletePresetButton.setBounds (bar.removeFromLeft (buttonW));
    }

    auto area = getLocalBounds().withTrimmedTop (headerH).reduced (margin);

    // Keyboard at the bottom, with the pitch and mod wheels to its left
    auto kb = area.removeFromBottom (keyboardH);
    auto wheels = kb.removeFromLeft (2 * wheelW + gap).withTrimmedBottom (wheelLabelH);
    pitchWheel.setBounds (wheels.removeFromLeft (wheelW));
    modWheel.setBounds (wheels.removeFromRight (wheelW));
    kb.removeFromLeft (gap);
    keyboard.setBounds (kb);
    keyboard.setKeyWidth ((float) kb.getWidth() / (float) numWhiteKeys);
    area.removeFromBottom (gap);

    // Sections, two rows from left to right
    auto row = area.removeFromTop (sectionH);
    oscArea  = row.removeFromLeft (oscW);             row.removeFromLeft (gap);
    osc2Area = row.removeFromLeft (sectionWidth (6)); row.removeFromLeft (gap);
    envArea  = row;

    area.removeFromTop (gap);
    row = area.removeFromTop (sectionH);
    filterArea    = row.removeFromLeft (sectionWidth (3)); row.removeFromLeft (gap);
    filterEnvArea = row.removeFromLeft (sectionWidth (4)); row.removeFromLeft (gap);
    lfoArea       = row.removeFromLeft (lfoW);             row.removeFromLeft (gap);
    wheelsArea    = row.removeFromLeft (sectionWidth (2)); row.removeFromLeft (gap);
    outArea       = row;

    auto content = [] (juce::Rectangle<int> section) { return section.reduced (pad).withTrimmedTop (titleH); };

    // Knobs side by side, centred in the section (matters for the wider Output section)
    auto layoutKnobs = [&] (juce::Rectangle<int> r, std::initializer_list<Knob*> knobs)
    {
        r = r.withSizeKeepingCentre ((int) knobs.size() * knobW, r.getHeight());
        for (auto* knob : knobs)
            knob->setBounds (r.removeFromLeft (knobW));
    };

    // Waveform picture with its menu underneath
    auto layoutWaveform = [] (juce::Rectangle<int> r, juce::ComboBox& box, juce::Rectangle<int>& display)
    {
        box.setBounds (r.removeFromBottom (28));
        r.removeFromBottom (8);
        display = r.withTrimmedTop (4);
    };

    // Osc 1: picture + menu, Width knob on the right
    auto osc = content (oscArea);
    pulseWidthKnob.setBounds (osc.removeFromRight (knobW));
    layoutWaveform (osc, waveBox, waveDisplay);

    // Osc 2: picture + menu, its own Width knob (as in Osc 1), then pitch and mix
    auto osc2 = content (osc2Area);
    layoutWaveform (osc2.removeFromLeft (knobW), osc2WaveBox, osc2Display);
    layoutKnobs (osc2, { &osc2PulseWidthKnob, &osc2Octave, &osc2Semi, &osc2Detune, &osc2Mix });

    layoutKnobs (content (envArea),       { &attack, &decay, &sustain, &release });
    layoutKnobs (content (filterArea),    { &cutoff, &resonance, &filterEnvAmount });
    layoutKnobs (content (filterEnvArea), { &filterAttack, &filterDecay, &filterSustain, &filterRelease });
    // LFO: Shape and Target menus stacked on the left, then Rate and Depth
    auto lfo = content (lfoArea);
    {
        constexpr int labelH = 18, boxH = 24, spacing = 8;
        auto menus = lfo.removeFromLeft (knobW).reduced (4, 0)
                        .withSizeKeepingCentre (knobW - 8, 2 * (labelH + boxH) + spacing);
        lfoShapeLabel  = menus.removeFromTop (labelH);
        lfoShapeBox.setBounds (menus.removeFromTop (boxH));
        menus.removeFromTop (spacing);
        lfoTargetLabel = menus.removeFromTop (labelH);
        lfoTargetBox.setBounds (menus.removeFromTop (boxH));
    }
    layoutKnobs (lfo, { &lfoRateKnob, &lfoDepthKnob });

    layoutKnobs (content (wheelsArea),    { &bendRange, &vibRate });
    layoutKnobs (content (outArea),       { &gain });
}
