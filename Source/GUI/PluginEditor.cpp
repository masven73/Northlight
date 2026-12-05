#include "GUI/PluginEditor.h"

namespace
{
    constexpr int margin       = 12;
    constexpr int gap          = 10;
    constexpr int pad          = 10;
    constexpr int headerH      = 44;
    constexpr int titleH       = 22;
    constexpr int sectionH     = 150;
    constexpr int knobW        = Knob::width;
    constexpr int keyboardH    = 90;
    constexpr int wheelW       = 30;
    constexpr int wheelLabelH  = 16;

    constexpr int lowestKey    = 36;   // C2
    constexpr int highestKey   = 96;   // C7
    constexpr int numWhiteKeys = 36;

    constexpr int sectionWidth (int numKnobs) { return numKnobs * knobW + 2 * pad; }

    // A column of menus (with labels) is wider than a knob, so the longest choices fit
    constexpr int menuW = knobW + 20;
    constexpr int menuSectionWidth (int numKnobs) { return menuW + sectionWidth (numKnobs); }

    // Three rows of sections: the sound sources, shaping and modulation, then effects and output.
    //   Osc 1 (picture + Width) | Osc 2 (picture + Width + 4) | Amp Envelope (4 + Velocity) | Voice (menu + Glide)
    //   Filter (menu + 5) | Filter Envelope (4) | LFO (menus + 2)
    //   Wheels (2) | Chorus (3) | Delay (menu + 4) | Reverb (3) | Output (1)
    // Wheels sits above the on-screen pitch and mod wheels it sets up.
    // The longest row sets the width; the last section of each row takes what's left.
    constexpr int oscW    = sectionWidth (2);   // waveform picture/menu + Width knob
    constexpr int filterW = menuSectionWidth (5);   // type menu + Cutoff, Resonance, Env Amount, Drive, Velocity
    constexpr int lfoW    = menuSectionWidth (2);   // shape/target menus + Rate + Depth
    constexpr int delayW  = menuSectionWidth (4);   // mode menu + Time, Feedback, Tone, Mix
    constexpr int voiceW  = menuSectionWidth (1);   // mode menu + Glide
    constexpr int topRowW    = oscW + sectionWidth (6) + sectionWidth (5) + voiceW + 3 * gap;
    constexpr int middleRowW = filterW + sectionWidth (4) + lfoW + 2 * gap;
    constexpr int bottomRowW = sectionWidth (2) + sectionWidth (3) + delayW + sectionWidth (3) + sectionWidth (1) + 4 * gap;
    constexpr int rowW = juce::jmax (topRowW, middleRowW, bottomRowW);

    constexpr int editorW = 2 * margin + rowW;
    constexpr int editorH = headerH + margin + 3 * sectionH + 3 * gap + keyboardH + margin;
}

//==============================================================================
NorthlightEditor::NorthlightEditor (NorthlightProcessor& p)
    : AudioProcessorEditor (p),
      synthProcessor (p),
      presetBar (p.presetManager),
      pulseWidthKnob (p.apvts, ParamID::pulseWidth, "Width"),
      osc2PulseWidthKnob (p.apvts, ParamID::osc2PulseWidth, "Width"),
      osc2Octave (p.apvts, ParamID::osc2Octave, "Octave"),
      osc2Semi   (p.apvts, ParamID::osc2Semi,   "Semi"),
      osc2Detune (p.apvts, ParamID::osc2Detune, "Detune"),
      osc2Mix    (p.apvts, ParamID::osc2Mix,    "Mix"),
      attack   (p.apvts, ParamID::attack,    "Attack"),
      decay     (p.apvts, ParamID::decay,     "Decay"),
      sustain   (p.apvts, ParamID::sustain,   "Sustain"),
      release   (p.apvts, ParamID::release,   "Release"),
      ampVelocity (p.apvts, ParamID::ampVelocity, "Velocity"),
      cutoff    (p.apvts, ParamID::cutoff,    "Cutoff"),
      resonance (p.apvts, ParamID::resonance, "Resonance"),
      filterEnvAmount (p.apvts, ParamID::filterEnvAmount, "Env Amount"),
      filterDrive     (p.apvts, ParamID::filterDrive,     "Drive"),
      filterVelocity  (p.apvts, ParamID::filterVelocity,  "Velocity"),
      filterAttack    (p.apvts, ParamID::filterAttack,    "Attack"),
      filterDecay     (p.apvts, ParamID::filterDecay,     "Decay"),
      filterSustain   (p.apvts, ParamID::filterSustain,   "Sustain"),
      filterRelease   (p.apvts, ParamID::filterRelease,   "Release"),
      lfoRateKnob     (p.apvts, ParamID::lfoRate,         "Rate"),
      lfoDepthKnob    (p.apvts, ParamID::lfoDepth,        "Depth"),
      bendRange (p.apvts, ParamID::bendRange, "Bend"),
      vibRate   (p.apvts, ParamID::vibRate,   "Vib Rate"),
      chorusRate  (p.apvts, ParamID::chorusRate,  "Rate"),
      chorusDepth (p.apvts, ParamID::chorusDepth, "Depth"),
      chorusMix   (p.apvts, ParamID::chorusMix,   "Mix"),
      delayTime     (p.apvts, ParamID::delayTime,     "Time"),
      delayFeedback (p.apvts, ParamID::delayFeedback, "Feedback"),
      delayTone     (p.apvts, ParamID::delayTone,     "Tone"),
      delayMix      (p.apvts, ParamID::delayMix,      "Mix"),
      reverbSize    (p.apvts, ParamID::reverbSize,    "Size"),
      reverbDamping (p.apvts, ParamID::reverbDamping, "Damping"),
      reverbMix     (p.apvts, ParamID::reverbMix,     "Mix"),
      gain      (p.apvts, ParamID::gain,      "Gain"),
      glide     (p.apvts, ParamID::glide,     "Glide"),
      keyboard  (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      isStandalone (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
{
    presetBar.onDialogClosed = [this] { restoreKeyboardFocus(); };
    addAndMakeVisible (presetBar);

    // Waveform: choices are taken from the parameter so they always match
    if (auto* wave = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (ParamID::wave)))
        waveBox.addItemList (wave->choices, 1);

    waveBox.setJustificationType (juce::Justification::centred);
    waveBox.onChange = [this] { updateWaveControls(); repaint (waveDisplay); };
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::wave, waveBox);
    addAndMakeVisible (waveBox);

    if (auto* wave2 = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (ParamID::osc2Wave)))
        osc2WaveBox.addItemList (wave2->choices, 1);

    osc2WaveBox.setJustificationType (juce::Justification::centred);
    osc2WaveBox.onChange = [this] { updateWaveControls(); repaint (osc2Display); };
    osc2WaveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::osc2Wave, osc2WaveBox);
    addAndMakeVisible (osc2WaveBox);

    pulseWidthParam     = p.apvts.getRawParameterValue (ParamID::pulseWidth);
    osc2PulseWidthParam = p.apvts.getRawParameterValue (ParamID::osc2PulseWidth);
    addAndMakeVisible (pulseWidthKnob);
    addAndMakeVisible (osc2PulseWidthKnob);
    updateWaveControls();

    // Filter, LFO, Delay and Voice menus: choices come from the parameters
    for (auto [box, paramID] : { std::pair { &filterTypeBox, ParamID::filterType },
                                 std::pair { &lfoShapeBox, ParamID::lfoShape }, std::pair { &lfoTargetBox, ParamID::lfoTarget },
                                 std::pair { &delayModeBox, ParamID::delayMode }, std::pair { &voiceModeBox, ParamID::voiceMode } })
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (paramID)))
            box->addItemList (choice->choices, 1);

        box->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (box);
    }

    filterTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::filterType, filterTypeBox);
    filterDrive.setTooltip ("Saturation before the filter. Harder notes drive harder.");
    ampVelocity.setTooltip ("How much velocity sets the volume. At 0 % every note plays at full level.");
    filterVelocity.setTooltip ("How much softer notes close the filter. The Cutoff knob is where the hardest notes play.");

    lfoShapeAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::lfoShape,  lfoShapeBox);
    lfoTargetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::lfoTarget, lfoTargetBox);
    delayModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::delayMode, delayModeBox);
    voiceModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ParamID::voiceMode, voiceModeBox);
    voiceModeBox.setTooltip ("Poly: chords. Mono: one note at a time. Legato: one note, and notes played "
                             "while another key is held slide without a new attack");

    for (auto* knob : { &lfoRateKnob, &lfoDepthKnob, &osc2Octave, &osc2Semi, &osc2Detune, &osc2Mix, &attack, &decay, &sustain, &release, &ampVelocity, &cutoff, &resonance, &filterEnvAmount, &filterDrive, &filterVelocity,
                        &filterAttack, &filterDecay, &filterSustain, &filterRelease, &bendRange, &vibRate, &chorusRate, &chorusDepth, &chorusMix,
                        &delayTime, &delayFeedback, &delayTone, &delayMix, &reverbSize, &reverbDamping, &reverbMix, &gain, &glide })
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

NorthlightEditor::~NorthlightEditor()
{
    setLookAndFeel (nullptr);
}

void NorthlightEditor::timerCallback()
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
    presetBar.refreshIfChanged();

    // Follow wheels moved on a hardware MIDI controller (but not while dragged on screen)
    if (! pitchWheel.isMouseButtonDown())
        pitchWheel.setValue (synthProcessor.getPitchWheel(), juce::dontSendNotification);

    if (! modWheel.isMouseButtonDown())
        modWheel.setValue (synthProcessor.getModWheel(), juce::dontSendNotification);
}

// Each Width knob only does something when its oscillator plays Pulse: dim it otherwise
void NorthlightEditor::updateWaveControls()
{
    auto update = [] (Knob& knob, bool isPulse)
    {
        if (knob.isEnabled() != isPulse)
        {
            knob.setEnabled (isPulse);
            knob.setAlpha (isPulse ? 1.0f : 0.35f);
        }
    };

    update (pulseWidthKnob,     waveBox.getSelectedItemIndex()     == Waveform::pulse);
    update (osc2PulseWidthKnob, osc2WaveBox.getSelectedItemIndex() == Waveform::pulse);
}

void NorthlightEditor::restoreKeyboardFocus()
{
    if (isStandalone)
        keyboard.grabKeyboardFocus();
}

//==============================================================================
void NorthlightEditor::paint (juce::Graphics& g)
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
    g.drawText ("NORTHLIGHT", titleArea, juce::Justification::centredLeft);
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("v" JucePlugin_VersionString, titleArea, juce::Justification::centredRight);

    drawSection (g, oscArea,       "Osc 1");
    drawSection (g, osc2Area,      "Osc 2");
    drawSection (g, envArea,       "Amp Envelope");
    drawSection (g, voiceArea,     "Voice");
    drawSection (g, filterArea,    "Filter");
    drawSection (g, filterEnvArea, "Filter Envelope");
    drawSection (g, lfoArea,       "LFO");
    drawSection (g, wheelsArea,    "Wheels");
    drawSection (g, chorusArea,    "Chorus");
    drawSection (g, delayArea,     "Delay");
    drawSection (g, reverbArea,    "Reverb");
    drawSection (g, outArea,       "Output");

    // Labels above the LFO and Delay menus (same style as the knob names)
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("Shape",  lfoShapeLabel,  juce::Justification::centred);
    g.drawText ("Target", lfoTargetLabel, juce::Justification::centred);
    g.drawText ("Mode",   delayModeLabel, juce::Justification::centred);
    g.drawText ("Mode",   voiceModeLabel, juce::Justification::centred);
    g.drawText ("Type",   filterTypeLabel, juce::Justification::centred);

    drawWaveform (g, waveDisplay, waveBox.getSelectedItemIndex(),     pulseWidthParam->load());
    drawWaveform (g, osc2Display, osc2WaveBox.getSelectedItemIndex(), osc2PulseWidthParam->load());

    // Wheel labels
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    for (auto [wheel, name] : { std::pair { &pitchWheel, "PITCH" }, std::pair { &modWheel, "MOD" } })
        g.drawText (name, wheel->getBounds().withY (wheel->getBottom()).withHeight (wheelLabelH).expanded (gap / 2, 0),
                    juce::Justification::centredBottom);
}

void NorthlightEditor::drawSection (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title) const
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

void NorthlightEditor::drawWaveform (juce::Graphics& g, juce::Rectangle<int> area, int waveform, float width) const
{
    const auto r = area.toFloat();
    g.setColour (Theme::background);
    g.fillRoundedRectangle (r, 6.0f);

    // Two cycles of the given waveform, drawn without the anti-aliasing the real oscillator uses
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
            case Waveform::sine:     v = std::sin (juce::MathConstants<float>::twoPi * phase);            break;
            case Waveform::saw:      v = 2.0f * phase - 1.0f;                                             break;
            case Waveform::square:   v = phase < 0.5f ? 1.0f : -1.0f;                                     break;
            case Waveform::triangle: v = 4.0f * std::abs (std::fmod (phase + 0.75f, 1.0f) - 0.5f) - 1.0f; break;
            case Waveform::pulse:    v = phase < width ? 1.0f : -1.0f;                                    break;
            default:                 v = noise.nextFloat() * 2.0f - 1.0f;                                 break;   // Noise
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
void NorthlightEditor::resized()
{
    // Preset bar, centred in the header
    presetBar.setBounds (juce::Rectangle<int> (PresetBar::preferredWidth, PresetBar::preferredHeight)
                             .withCentre ({ getWidth() / 2, headerH / 2 }));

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

    // Sections, three rows from left to right
    auto row = area.removeFromTop (sectionH);
    oscArea  = row.removeFromLeft (oscW);             row.removeFromLeft (gap);
    osc2Area = row.removeFromLeft (sectionWidth (6)); row.removeFromLeft (gap);
    envArea  = row.removeFromLeft (sectionWidth (5)); row.removeFromLeft (gap);
    voiceArea = row;

    area.removeFromTop (gap);
    row = area.removeFromTop (sectionH);
    filterArea    = row.removeFromLeft (filterW);          row.removeFromLeft (gap);
    filterEnvArea = row.removeFromLeft (sectionWidth (4)); row.removeFromLeft (gap);
    lfoArea       = row;

    area.removeFromTop (gap);
    row = area.removeFromTop (sectionH);
    wheelsArea = row.removeFromLeft (sectionWidth (2)); row.removeFromLeft (gap);
    chorusArea = row.removeFromLeft (sectionWidth (3)); row.removeFromLeft (gap);
    delayArea  = row.removeFromLeft (delayW);           row.removeFromLeft (gap);
    reverbArea = row.removeFromLeft (sectionWidth (3)); row.removeFromLeft (gap);
    outArea    = row;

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

    // Menus with a label above each, stacked and centred in a menu column (menuW)
    auto layoutMenus = [] (juce::Rectangle<int> column, std::initializer_list<std::pair<juce::Rectangle<int>*, juce::ComboBox*>> menus)
    {
        constexpr int labelH = 18, boxH = 24, spacing = 8;
        const int height = (int) menus.size() * (labelH + boxH) + ((int) menus.size() - 1) * spacing;
        column = column.withSizeKeepingCentre (menuW - 8, height);

        for (auto [label, box] : menus)
        {
            *label = column.removeFromTop (labelH);
            box->setBounds (column.removeFromTop (boxH));
            column.removeFromTop (spacing);
        }
    };

    layoutKnobs (content (envArea),       { &attack, &decay, &sustain, &release, &ampVelocity });

    // Voice: Mode menu, then Glide
    auto voice = content (voiceArea);
    voice = voice.withSizeKeepingCentre (menuW + knobW, voice.getHeight());
    layoutMenus (voice.removeFromLeft (menuW), { { &voiceModeLabel, &voiceModeBox } });
    layoutKnobs (voice, { &glide });
    // Filter: Type menu on the left, then the knobs
    auto filterContent = content (filterArea);
    layoutMenus (filterContent.removeFromLeft (menuW), { { &filterTypeLabel, &filterTypeBox } });
    layoutKnobs (filterContent, { &cutoff, &resonance, &filterEnvAmount, &filterDrive, &filterVelocity });
    layoutKnobs (content (filterEnvArea), { &filterAttack, &filterDecay, &filterSustain, &filterRelease });

    // LFO: Shape and Target menus on the left, then Rate and Depth (centred: it's the row's last, wider section)
    auto lfo = content (lfoArea);
    lfo = lfo.withSizeKeepingCentre (menuW + 2 * knobW, lfo.getHeight());
    layoutMenus (lfo.removeFromLeft (menuW), { { &lfoShapeLabel, &lfoShapeBox }, { &lfoTargetLabel, &lfoTargetBox } });
    layoutKnobs (lfo, { &lfoRateKnob, &lfoDepthKnob });

    layoutKnobs (content (wheelsArea),    { &bendRange, &vibRate });
    layoutKnobs (content (chorusArea),    { &chorusRate, &chorusDepth, &chorusMix });

    // Delay: Mode menu on the left, then the knobs
    auto delay = content (delayArea);
    layoutMenus (delay.removeFromLeft (menuW), { { &delayModeLabel, &delayModeBox } });
    layoutKnobs (delay, { &delayTime, &delayFeedback, &delayTone, &delayMix });

    layoutKnobs (content (reverbArea),    { &reverbSize, &reverbDamping, &reverbMix });
    layoutKnobs (content (outArea),       { &gain });
}
