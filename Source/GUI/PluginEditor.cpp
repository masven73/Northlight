#include "GUI/PluginEditor.h"
#include "GUI/AppIcon.h"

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

    // Four rows of sections: the sound sources, the envelopes, filter, LFO and output, then wheels and effects.
    //   Osc 1 (picture + Width + sub menus + Sub Mix) | Osc 2 (picture + Width + 4) | Voice (menu + Glide + Unison Voices, Detune, Width, Spread)
    //   Amp Envelope (menu + 4 + Velocity) | Filter Envelope (menu + 4) | Pitch Envelope (2)
    //   Filter (menus + 6) | LFO (menus + sync menu + 2) | Output (1)
    //   Wheels (2) | Chorus (menu + 3) | Delay (menus + 4) | Reverb (3)
    // Wheels sits above the on-screen pitch and mod wheels it sets up.
    // The longest row sets the width; the last section of each row (LFO in the third) takes what's left.
    constexpr int oscW    = menuSectionWidth (3);   // waveform picture/menu + Width knob, sub Wave/Octave menus + Sub Mix
    constexpr int filterW = menuSectionWidth (6);   // type and slope menus + Cutoff, Resonance, Env Amount, Key Track, Drive, Velocity
    constexpr int envW    = menuSectionWidth (5);   // curve menu + Attack, Decay, Sustain, Release, Velocity
    constexpr int filterEnvW = menuSectionWidth (4);   // curve menu + Attack, Decay, Sustain, Release
    constexpr int lfoW    = menuSectionWidth (2) + menuW;   // shape/target menus + sync menu + Rate + Depth
    constexpr int delayW  = menuSectionWidth (4);   // mode menu + Time, Feedback, Tone, Mix
    constexpr int chorusW = menuSectionWidth (3);   // mode menu + Rate, Depth, Mix
    constexpr int voiceW  = menuSectionWidth (5);   // mode menu + Glide, Voices, Detune, Width, Spread
    constexpr int row1W = oscW + sectionWidth (6) + voiceW + 2 * gap;
    constexpr int row2W = envW + filterEnvW + sectionWidth (2) + 2 * gap;
    constexpr int row3W = filterW + lfoW + sectionWidth (1) + 2 * gap;
    constexpr int row4W = sectionWidth (2) + chorusW + delayW + sectionWidth (3) + 3 * gap;
    constexpr int rowW = juce::jmax (row1W, row2W, row3W, row4W);
    constexpr int numRows = 4;

    // The design size: the layout is worked out at this size, then scaled to the window
    constexpr int editorW = 2 * margin + rowW;
    constexpr int editorH = headerH + margin + numRows * sectionH + numRows * gap + keyboardH + margin;

    // How far the window can be scaled, and where its scale is kept (in the plugin's state, so a DAW project
    // reopens it at the same size; presets only store parameters, so they don't carry it)
    constexpr double minScale = 0.6, maxScale = 1.6;
    const juce::Identifier scaleProperty ("editorScale");
}

//==============================================================================
NorthlightEditor::NorthlightEditor (NorthlightProcessor& p)
    : AudioProcessorEditor (p),
      synthProcessor (p),
      presetBar (p.presetManager),
      waveMenu           (p.apvts, ParamID::wave),
      pulseWidthKnob     (p.apvts, ParamID::pulseWidth,     "Width"),
      subWaveMenu        (p.apvts, ParamID::subWave,        "Sub"),
      subOctaveMenu      (p.apvts, ParamID::subOctave,      "Sub Octave"),
      subMix             (p.apvts, ParamID::subMix,         "Sub Mix"),
      osc2WaveMenu       (p.apvts, ParamID::osc2Wave),
      osc2PulseWidthKnob (p.apvts, ParamID::osc2PulseWidth, "Width"),
      osc2Octave         (p.apvts, ParamID::osc2Octave,     "Octave"),
      osc2Semi           (p.apvts, ParamID::osc2Semi,       "Semi"),
      osc2Detune         (p.apvts, ParamID::osc2Detune,     "Detune"),
      osc2Mix            (p.apvts, ParamID::osc2Mix,        "Mix"),
      ampEnvCurveMenu    (p.apvts, ParamID::ampEnvCurve,    "Curve"),
      attack             (p.apvts, ParamID::attack,         "Attack"),
      decay              (p.apvts, ParamID::decay,          "Decay"),
      sustain            (p.apvts, ParamID::sustain,        "Sustain"),
      release            (p.apvts, ParamID::release,        "Release"),
      ampVelocity        (p.apvts, ParamID::ampVelocity,    "Velocity"),
      voiceModeMenu      (p.apvts, ParamID::voiceMode,      "Mode"),
      unisonPhaseMenu    (p.apvts, ParamID::unisonPhase,    "Phase"),
      glide              (p.apvts, ParamID::glide,          "Glide"),
      unisonVoices       (p.apvts, ParamID::unisonVoices,   "Voices"),
      unisonDetune       (p.apvts, ParamID::unisonDetune,   "Detune"),
      unisonWidth        (p.apvts, ParamID::unisonWidth,    "Width"),
      voiceSpread        (p.apvts, ParamID::voiceSpread,    "Spread"),
      filterTypeMenu     (p.apvts, ParamID::filterType,     "Type"),
      filterSlopeMenu    (p.apvts, ParamID::filterSlope,    "Slope"),
      cutoff             (p.apvts, ParamID::cutoff,         "Cutoff"),
      resonance          (p.apvts, ParamID::resonance,      "Resonance"),
      filterEnvAmount    (p.apvts, ParamID::filterEnvAmount, "Env Amount"),
      filterKeyTrack     (p.apvts, ParamID::filterKeyTrack, "Key Track"),
      filterDrive        (p.apvts, ParamID::filterDrive,    "Drive"),
      filterVelocity     (p.apvts, ParamID::filterVelocity, "Velocity"),
      filterEnvCurveMenu (p.apvts, ParamID::filterEnvCurve, "Curve"),
      filterAttack       (p.apvts, ParamID::filterAttack,   "Attack"),
      filterDecay        (p.apvts, ParamID::filterDecay,    "Decay"),
      filterSustain      (p.apvts, ParamID::filterSustain,  "Sustain"),
      filterRelease      (p.apvts, ParamID::filterRelease,  "Release"),
      pitchEnvAmount     (p.apvts, ParamID::pitchEnvAmount, "Amount"),
      pitchEnvDecay      (p.apvts, ParamID::pitchEnvDecay,  "Decay"),
      lfoShapeMenu       (p.apvts, ParamID::lfoShape,       "Shape"),
      lfoTargetMenu      (p.apvts, ParamID::lfoTarget,      "Target"),
      lfoSyncMenu        (p.apvts, ParamID::lfoSync,        "Sync"),
      lfoRateKnob        (p.apvts, ParamID::lfoRate,        "Rate"),
      lfoDepthKnob       (p.apvts, ParamID::lfoDepth,       "Depth"),
      bendRange          (p.apvts, ParamID::bendRange,      "Bend"),
      vibRate            (p.apvts, ParamID::vibRate,        "Vib Rate"),
      chorusModeMenu     (p.apvts, ParamID::chorusMode,     "Mode"),
      chorusRate         (p.apvts, ParamID::chorusRate,     "Rate"),
      chorusDepth        (p.apvts, ParamID::chorusDepth,    "Depth"),
      chorusMix          (p.apvts, ParamID::chorusMix,      "Mix"),
      delayModeMenu      (p.apvts, ParamID::delayMode,      "Mode"),
      delaySyncMenu      (p.apvts, ParamID::delaySync,      "Sync"),
      delayTime          (p.apvts, ParamID::delayTime,      "Time"),
      delayFeedback      (p.apvts, ParamID::delayFeedback,  "Feedback"),
      delayTone          (p.apvts, ParamID::delayTone,      "Tone"),
      delayMix           (p.apvts, ParamID::delayMix,       "Mix"),
      reverbSize         (p.apvts, ParamID::reverbSize,     "Size"),
      reverbDamping      (p.apvts, ParamID::reverbDamping,  "Damping"),
      reverbMix          (p.apvts, ParamID::reverbMix,      "Mix"),
      gain               (p.apvts, ParamID::gain,           "Gain"),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      isStandalone (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
{
    appIcon = juce::ImageCache::getFromMemory (AppIcon::png, (int) sizeof (AppIcon::png));

    canvas.onPaint = [this] (juce::Graphics& g) { paintCanvas (g); };
    addAndMakeVisible (canvas);

    presetBar.onDialogClosed = [this] { restoreKeyboardFocus(); };
    canvas.addAndMakeVisible (presetBar);

    // Waveform menus redraw their picture and dim the Width knob when Pulse isn't chosen;
    // the Sync menus dim the Rate and Time knobs they replace
    pulseWidthParam     = getRawParameter (p.apvts, ParamID::pulseWidth);
    osc2PulseWidthParam = getRawParameter (p.apvts, ParamID::osc2PulseWidth);
    waveMenu.onChange     = [this] { updateDimmedKnobs(); canvas.repaint (waveDisplay); };
    osc2WaveMenu.onChange = [this] { updateDimmedKnobs(); canvas.repaint (osc2Display); };
    lfoSyncMenu.onChange   = [this] { updateDimmedKnobs(); };
    delaySyncMenu.onChange = [this] { updateDimmedKnobs(); };
    chorusModeMenu.onChange = [this] { updateDimmedKnobs(); };
    updateDimmedKnobs();

    // Tooltips for the controls whose name doesn't say it all
    voiceModeMenu.setTooltip ("Poly: chords. Mono: one note at a time. Legato: one note, and notes played "
                              "while another key is held slide without a new attack");
    subWaveMenu.setTooltip ("The sub-oscillator's waveform. It plays under Osc 1 (following its pitch, glide and bends), "
                            "once per note and in the centre, also with Unison.");
    subOctaveMenu.setTooltip ("How far below Osc 1 the sub-oscillator plays.");
    subMix.setTooltip ("Sub-oscillator level, added to Osc 1 and Osc 2. 0 % = off; 100 % = as loud as Osc 1.");
    ampVelocity.setTooltip ("How much velocity sets the volume. At 0 % every note plays at full level.");
    filterSlopeMenu.setTooltip ("How steeply the filter cuts: 12 dB per octave is soft and open, 24 dB is steeper and rounder, "
                                "like the classic analog synths.");
    unisonVoices.setTooltip ("Unison: how many copies of the oscillators (each with its own filter) every note plays. "
                             "Off = one, as on a normal synth. Applies from the next note.");
    unisonDetune.setTooltip ("How far the unison copies are tuned apart: the outermost ones sit this many cents below "
                             "and above the note.");
    unisonWidth.setTooltip ("How far the unison copies are spread across the stereo field. 0 % keeps them in the centre.");
    unisonPhaseMenu.setTooltip ("How the unison copies start each note. Random: each somewhere in its cycle, smooth and "
                                "even (pads, supersaws). Sync: all together, for a punchy attack and a solid low end "
                                "(basses, plucks); detuned copies then drift apart.");
    voiceSpread.setTooltip ("Small fixed differences in pitch, cutoff and envelope times between the voices (and the "
                            "unison copies), like the voices of an analog synth. 0 %: all identical.");
    filterKeyTrack.setTooltip ("How much the cutoff follows the note played: at 100 % it moves an octave with each octave, "
                               "so every note has the same tone. Middle C (C4) plays at the Cutoff knob's value.");
    ampEnvCurveMenu.setTooltip ("Linear: straight lines. Analog: falls fast right after the peak and then slows, like an "
                                "analog synth's envelope; plucks and basses sound snappier.");
    filterEnvCurveMenu.setTooltip ("Linear: straight lines. Analog: falls fast right after the peak and then slows, like an "
                                   "analog synth's envelope; gives a filter sweep its bite.");
    filterDrive.setTooltip ("Saturation before the filter. Harder notes drive harder.");
    filterVelocity.setTooltip ("How much softer notes close the filter. The Cutoff knob is where the hardest notes play.");
    pitchEnvAmount.setTooltip ("How far each note starts above (or below) its pitch, in semitones. It then slides to the note: "
                               "+24 with a short Decay gives an analog kick drum.");
    pitchEnvDecay.setTooltip ("How long the pitch takes to reach the note.");
    lfoSyncMenu.setTooltip ("Off: the Rate knob sets the speed. A note length: one LFO cycle per note length, following the "
                            "tempo (the DAW's, or 120 BPM in the standalone app).");
    chorusModeMenu.setTooltip ("Classic: the Rate and Depth knobs set the sweep. I, II and I+II: the fixed modes of a classic "
                               "80s polysynth's chorus (slow, faster, fast and shallow), with its darker tone and wide stereo.");
    delaySyncMenu.setTooltip ("Off: the Time knob sets the echo time. A note length: echoes on the beat, following the "
                              "tempo (the DAW's, or 120 BPM in the standalone app). Up to 2 s.");

    for (auto* menu : { &waveMenu, &subWaveMenu, &subOctaveMenu, &osc2WaveMenu, &ampEnvCurveMenu, &voiceModeMenu, &unisonPhaseMenu, &filterTypeMenu, &filterSlopeMenu,
                        &filterEnvCurveMenu,
                        &lfoShapeMenu, &lfoTargetMenu, &lfoSyncMenu, &chorusModeMenu, &delayModeMenu, &delaySyncMenu })
        canvas.addAndMakeVisible (menu);

    for (auto* knob : { &pulseWidthKnob, &subMix, &osc2PulseWidthKnob, &osc2Octave, &osc2Semi, &osc2Detune, &osc2Mix,
                        &attack, &decay, &sustain, &release, &ampVelocity,
                        &glide, &unisonVoices, &unisonDetune, &unisonWidth, &voiceSpread,
                        &cutoff, &resonance, &filterEnvAmount, &filterKeyTrack, &filterDrive, &filterVelocity,
                        &filterAttack, &filterDecay, &filterSustain, &filterRelease, &pitchEnvAmount, &pitchEnvDecay,
                        &lfoRateKnob, &lfoDepthKnob,
                        &bendRange, &vibRate, &chorusRate, &chorusDepth, &chorusMix,
                        &delayTime, &delayFeedback, &delayTone, &delayMix, &reverbSize, &reverbDamping, &reverbMix, &gain })
        canvas.addAndMakeVisible (knob);

    // Pitch and mod wheels
    pitchWheel.setValue (p.getPitchWheel(), juce::dontSendNotification);
    modWheel.setValue (p.getModWheel(), juce::dontSendNotification);
    pitchWheel.onValueChange = [this] { synthProcessor.setPitchWheelFromUI ((int) pitchWheel.getValue()); };
    modWheel.onValueChange   = [this] { synthProcessor.setModWheelFromUI   ((int) modWheel.getValue()); };
    pitchWheel.setTooltip ("Pitch bend (range: Bend knob)");
    modWheel.setTooltip ("Vibrato amount (speed: Vib Rate knob)");
    canvas.addAndMakeVisible (pitchWheel);
    canvas.addAndMakeVisible (modWheel);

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
    canvas.addAndMakeVisible (keyboard);

    // Set after all children are added, so the knobs' text boxes also get the theme colours
    setLookAndFeel (&lookAndFeel);

    canvas.setBounds (0, 0, editorW, editorH);
    layOutCanvas();

    // Scalable window: drag the corner; the proportions stay. Starts at the size it last had.
    // (Read first: setting the limits resizes the still empty window to the smallest size.)
    const double scale = juce::jlimit (minScale, maxScale, (double) p.apvts.state.getProperty (scaleProperty, 1.0));
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (editorW * minScale), juce::roundToInt (editorH * minScale),
                     juce::roundToInt (editorW * maxScale), juce::roundToInt (editorH * maxScale));
    getConstrainer()->setFixedAspectRatio ((double) editorW / (double) editorH);

    setSize (juce::roundToInt (editorW * scale), juce::roundToInt (editorH * scale));
    sizeRestored = true;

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

    // Waveform, pulse width or sync changed (also from the host or a preset): update the pictures and dimmed knobs
    updateDimmedKnobs();
    if (pulseWidthKnob.isEnabled() && ! juce::exactlyEqual (pulseWidthParam->load(), shownPulseWidth))
    {
        shownPulseWidth = pulseWidthParam->load();
        canvas.repaint (waveDisplay);
    }

    if (osc2PulseWidthKnob.isEnabled() && ! juce::exactlyEqual (osc2PulseWidthParam->load(), shownOsc2PulseWidth))
    {
        shownOsc2PulseWidth = osc2PulseWidthParam->load();
        canvas.repaint (osc2Display);
    }

    // The host can change the preset too (program change, loading a project)
    presetBar.refreshIfChanged();

    // Follow wheels moved on a hardware MIDI controller (but not while dragged on screen)
    if (! pitchWheel.isMouseButtonDown())
        pitchWheel.setValue (synthProcessor.getPitchWheel(), juce::dontSendNotification);

    if (! modWheel.isMouseButtonDown())
        modWheel.setValue (synthProcessor.getModWheel(), juce::dontSendNotification);
}

// Dim the knobs that do nothing with the current settings: each Width knob unless its oscillator plays Pulse,
// LFO Rate and Delay Time while synced to the tempo, Chorus Rate and Depth in the fixed chorus modes
void NorthlightEditor::updateDimmedKnobs()
{
    auto update = [] (Knob& knob, bool isActive)
    {
        if (knob.isEnabled() != isActive)
        {
            knob.setEnabled (isActive);
            knob.setAlpha (isActive ? 1.0f : 0.35f);
        }
    };

    update (pulseWidthKnob,     waveMenu.getSelectedIndex()     == Waveform::pulse);
    update (osc2PulseWidthKnob, osc2WaveMenu.getSelectedIndex() == Waveform::pulse);
    update (lfoRateKnob,        lfoSyncMenu.getSelectedIndex()   == SyncDivision::off);
    update (delayTime,          delaySyncMenu.getSelectedIndex() == SyncDivision::off);
    update (chorusRate,         chorusModeMenu.getSelectedIndex() == ChorusMode::classic);
    update (chorusDepth,        chorusModeMenu.getSelectedIndex() == ChorusMode::classic);
}

// The standalone app's window draws its own title bar: give it the app icon too (a DAW's window is left alone)
void NorthlightEditor::parentHierarchyChanged()
{
    if (isStandalone)
        if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            window->setIcon (appIcon);
}

void NorthlightEditor::restoreKeyboardFocus()
{
    if (isStandalone)
        keyboard.grabKeyboardFocus();
}

//==============================================================================
void NorthlightEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);   // the canvas covers it all (this only shows while resizing)
}

void NorthlightEditor::paintCanvas (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    // Header bar
    auto headerArea = canvas.getLocalBounds().removeFromTop (headerH);
    g.setColour (Theme::header);
    g.fillRect (headerArea);
    g.setColour (Theme::outline);
    g.fillRect (headerArea.removeFromBottom (1));

    auto titleArea = headerArea.reduced (margin + 4, 0);

    // The app icon, then the name
    constexpr int iconSize = 28;
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (appIcon, titleArea.removeFromLeft (iconSize).withSizeKeepingCentre (iconSize, iconSize).toFloat(),
                 juce::RectanglePlacement::centred);
    titleArea.removeFromLeft (10);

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
    drawSection (g, pitchEnvArea,  "Pitch Envelope");
    drawSection (g, lfoArea,       "LFO");
    drawSection (g, wheelsArea,    "Wheels");
    drawSection (g, chorusArea,    "Chorus");
    drawSection (g, delayArea,     "Delay");
    drawSection (g, reverbArea,    "Reverb");
    drawSection (g, outArea,       "Output");

    drawWaveform (g, waveDisplay, waveMenu.getSelectedIndex(),     pulseWidthParam->load());
    drawWaveform (g, osc2Display, osc2WaveMenu.getSelectedIndex(), osc2PulseWidthParam->load());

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
// The window was resized: scale the canvas to fit, and remember the scale
void NorthlightEditor::resized()
{
    const float scale = (float) getWidth() / (float) editorW;
    canvas.setTransform (juce::AffineTransform::scale (scale));

    if (sizeRestored)
        synthProcessor.apvts.state.setProperty (scaleProperty, scale, nullptr);
}

// Lays out everything at the design size (once: scaling the window only changes the canvas's transform)
void NorthlightEditor::layOutCanvas()
{
    // Preset bar, centred in the header
    presetBar.setBounds (juce::Rectangle<int> (PresetBar::preferredWidth, PresetBar::preferredHeight)
                             .withCentre ({ editorW / 2, headerH / 2 }));

    auto area = canvas.getLocalBounds().withTrimmedTop (headerH).reduced (margin);

    // Keyboard at the bottom, with the pitch and mod wheels to its left
    auto kb = area.removeFromBottom (keyboardH);
    auto wheels = kb.removeFromLeft (2 * wheelW + gap).withTrimmedBottom (wheelLabelH);
    pitchWheel.setBounds (wheels.removeFromLeft (wheelW));
    modWheel.setBounds (wheels.removeFromRight (wheelW));
    kb.removeFromLeft (gap);
    keyboard.setBounds (kb);
    keyboard.setKeyWidth ((float) kb.getWidth() / (float) numWhiteKeys);
    area.removeFromBottom (gap);

    // Sections, four rows from left to right
    auto row = area.removeFromTop (sectionH);
    oscArea   = row.removeFromLeft (oscW);             row.removeFromLeft (gap);
    osc2Area  = row.removeFromLeft (sectionWidth (6)); row.removeFromLeft (gap);
    voiceArea = row;

    area.removeFromTop (gap);
    row = area.removeFromTop (sectionH);
    envArea       = row.removeFromLeft (envW);             row.removeFromLeft (gap);
    filterEnvArea = row.removeFromLeft (filterEnvW);       row.removeFromLeft (gap);
    pitchEnvArea  = row;

    area.removeFromTop (gap);
    row = area.removeFromTop (sectionH);
    filterArea = row.removeFromLeft (filterW);           row.removeFromLeft (gap);
    outArea    = row.removeFromRight (sectionWidth (1)); row.removeFromRight (gap);
    lfoArea    = row;

    area.removeFromTop (gap);
    row = area.removeFromTop (sectionH);
    wheelsArea   = row.removeFromLeft (sectionWidth (2)); row.removeFromLeft (gap);
    chorusArea = row.removeFromLeft (chorusW);          row.removeFromLeft (gap);
    delayArea  = row.removeFromLeft (delayW);           row.removeFromLeft (gap);
    reverbArea = row;

    auto content = [] (juce::Rectangle<int> section) { return section.reduced (pad).withTrimmedTop (titleH); };

    // Knobs side by side, centred in the section (matters for a row's last section, which can be wider)
    auto layoutKnobs = [&] (juce::Rectangle<int> r, std::initializer_list<Knob*> knobs)
    {
        r = r.withSizeKeepingCentre ((int) knobs.size() * knobW, r.getHeight());
        for (auto* knob : knobs)
            knob->setBounds (r.removeFromLeft (knobW));
    };

    // Waveform picture with its menu underneath
    auto layoutWaveform = [] (juce::Rectangle<int> r, Menu& menu, juce::Rectangle<int>& display)
    {
        menu.setBounds (r.removeFromBottom (28));
        r.removeFromBottom (8);
        display = r.withTrimmedTop (4);
    };

    // Osc 1: picture + menu and the Width knob, then the sub-oscillator's menus and Sub Mix on the right
    auto osc = content (oscArea);
    auto subControls = osc.removeFromRight (menuW + knobW);
    pulseWidthKnob.setBounds (osc.removeFromRight (knobW));
    layoutWaveform (osc, waveMenu, waveDisplay);

    // Osc 2: picture + menu, its own Width knob (as in Osc 1), then pitch and mix
    auto osc2 = content (osc2Area);
    layoutWaveform (osc2.removeFromLeft (knobW), osc2WaveMenu, osc2Display);
    layoutKnobs (osc2, { &osc2PulseWidthKnob, &osc2Octave, &osc2Semi, &osc2Detune, &osc2Mix });

    // Menus with a label above each, stacked and centred in a menu column (menuW)
    auto layoutMenus = [] (juce::Rectangle<int> column, std::initializer_list<Menu*> menus)
    {
        constexpr int spacing = 8;
        int height = ((int) menus.size() - 1) * spacing;
        for (auto* menu : menus)
            height += menu->getPreferredHeight();

        column = column.withSizeKeepingCentre (menuW - 8, height);

        for (auto* menu : menus)
        {
            menu->setBounds (column.removeFromTop (menu->getPreferredHeight()));
            column.removeFromTop (spacing);
        }
    };

    layoutMenus (subControls.removeFromLeft (menuW), { &subWaveMenu, &subOctaveMenu });
    subMix.setBounds (subControls.removeFromLeft (knobW));

    // Amp Envelope: Curve menu on the left, then the knobs
    auto env = content (envArea);
    layoutMenus (env.removeFromLeft (menuW), { &ampEnvCurveMenu });
    layoutKnobs (env, { &attack, &decay, &sustain, &release, &ampVelocity });

    // Voice: Mode and (unison) Phase menus, Glide, then the unison knobs (centred: it's the row's last section, which can be wider)
    auto voice = content (voiceArea);
    voice = voice.withSizeKeepingCentre (menuW + 5 * knobW, voice.getHeight());
    layoutMenus (voice.removeFromLeft (menuW), { &voiceModeMenu, &unisonPhaseMenu });
    layoutKnobs (voice, { &glide, &unisonVoices, &unisonDetune, &unisonWidth, &voiceSpread });
    // Filter: Type and Slope menus on the left, then the knobs
    auto filterContent = content (filterArea);
    layoutMenus (filterContent.removeFromLeft (menuW), { &filterTypeMenu, &filterSlopeMenu });
    layoutKnobs (filterContent, { &cutoff, &resonance, &filterEnvAmount, &filterKeyTrack, &filterDrive, &filterVelocity });

    auto filterEnvContent = content (filterEnvArea);
    layoutMenus (filterEnvContent.removeFromLeft (menuW), { &filterEnvCurveMenu });
    layoutKnobs (filterEnvContent, { &filterAttack, &filterDecay, &filterSustain, &filterRelease });

    // LFO: Shape and Target menus on the left, the Sync menu, then Rate and Depth
    // (centred: it's the row's last section, which can be wider)
    auto lfo = content (lfoArea);
    lfo = lfo.withSizeKeepingCentre (2 * menuW + 2 * knobW, lfo.getHeight());
    layoutMenus (lfo.removeFromLeft (menuW), { &lfoShapeMenu, &lfoTargetMenu });
    layoutMenus (lfo.removeFromLeft (menuW), { &lfoSyncMenu });
    layoutKnobs (lfo, { &lfoRateKnob, &lfoDepthKnob });

    layoutKnobs (content (wheelsArea),    { &bendRange, &vibRate });
    layoutKnobs (content (pitchEnvArea),  { &pitchEnvAmount, &pitchEnvDecay });
    // Chorus: Mode menu on the left, then the knobs
    auto chorus = content (chorusArea);
    layoutMenus (chorus.removeFromLeft (menuW), { &chorusModeMenu });
    layoutKnobs (chorus, { &chorusRate, &chorusDepth, &chorusMix });

    // Delay: Mode and Sync menus on the left, then the knobs
    auto delay = content (delayArea);
    layoutMenus (delay.removeFromLeft (menuW), { &delayModeMenu, &delaySyncMenu });
    layoutKnobs (delay, { &delayTime, &delayFeedback, &delayTone, &delayMix });

    layoutKnobs (content (reverbArea),    { &reverbSize, &reverbDamping, &reverbMix });
    layoutKnobs (content (outArea),       { &gain });
}
