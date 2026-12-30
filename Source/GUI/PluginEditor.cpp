#include "GUI/PluginEditor.h"
#include "GUI/AppIcon.h"

namespace
{
    constexpr int margin       = 12;
    constexpr int gap          = 10;
    constexpr int headerH      = 44;
    constexpr int sectionH     = 150;
    constexpr int keyboardH    = 90;
    constexpr int wheelW       = 30;
    constexpr int wheelLabelH  = 16;

    constexpr int lowestKey    = 36;   // C2
    constexpr int highestKey   = 96;   // C7
    constexpr int numWhiteKeys = 36;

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
      arpeggiator (p.apvts),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      isStandalone (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
{
    appIcon = juce::ImageCache::getFromMemory (AppIcon::png, (int) sizeof (AppIcon::png));

    canvas.onPaint = [this] (juce::Graphics& g) { paintCanvas (g); };
    addAndMakeVisible (canvas);

    presetBar.onDialogClosed = [this] { restoreKeyboardFocus(); };
    canvas.addAndMakeVisible (presetBar);

    createPanels();
    canvas.addAndMakeVisible (arpeggiator);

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

    // The design size: the longest row of panels sets the width
    int rowWidth = 0;
    for (const auto& row : rows)
    {
        int width = ((int) row.size() - 1) * gap;
        for (auto* panel : row)
            width += panel->getPreferredWidth();

        rowWidth = juce::jmax (rowWidth, width);
    }

    designWidth  = 2 * margin + rowWidth;
    designHeight = headerH + margin + (int) numRows * (sectionH + gap) + ArpeggiatorStrip::height + gap + keyboardH + margin;

    canvas.setBounds (0, 0, designWidth, designHeight);
    layOutCanvas();

    // Scalable window: drag the corner; the proportions stay. Starts at the size it last had.
    // (Read first: setting the limits resizes the still empty window to the smallest size.)
    const double scale = juce::jlimit (minScale, maxScale, (double) p.apvts.state.getProperty (scaleProperty, 1.0));
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (designWidth * minScale), juce::roundToInt (designHeight * minScale),
                     juce::roundToInt (designWidth * maxScale), juce::roundToInt (designHeight * maxScale));
    getConstrainer()->setFixedAspectRatio ((double) designWidth / (double) designHeight);

    setSize (juce::roundToInt (designWidth * scale), juce::roundToInt (designHeight * scale));
    sizeRestored = true;

    // Standalone app: give the keyboard focus so the computer keyboard plays notes.
    // Not done in a DAW, where it would steal the host's keyboard shortcuts.
    if (isStandalone)
        focusCountdown = 12;   // ~400 ms at 30 Hz

    startTimerHz (30);
}

Panel& NorthlightEditor::addPanel (size_t row, const juce::String& title)
{
    auto* panel = panels.add (new Panel (synthProcessor.apvts, title));
    canvas.addAndMakeVisible (panel);
    rows[row].push_back (panel);
    return *panel;
}

// The panels and their controls, row by row from left to right, in the order the sound flows:
//   Osc 1 | Sub + Noise | Osc 2 | Unison         the sound sources
//   Filter | Filter Envelope | Pitch Envelope    the filter, and the envelopes that move it and the pitch
//   Amp Envelope | LFO 1 | LFO 2                 the volume's envelope, and the LFOs
//   Voice | Chorus | Delay | Reverb | Output     how notes are played, the effects in their order, the master volume
// The arpeggiator has its own strip (ArpeggiatorStrip) between the panels and the keyboard.
void NorthlightEditor::createPanels()
{
    using namespace ParamID;

    // Row 1: the sound sources. Each PW knob only does something on the Pulse waveform.
    auto& osc1 = addPanel (0, "Osc 1");
    auto& osc1Wave = osc1.addWaveform (wave, pulseWidth);
    osc1.dimUnless (osc1.addKnob (pulseWidth, "PW", "Pulse width (Pulse waveform only)."), osc1Wave, Waveform::pulse);

    auto& sub = addPanel (0, "Sub + Noise");
    sub.addMenu (subWave, "Wave", "The sub-oscillator's waveform. It plays under Osc 1 (following its pitch, glide and bends), "
                                  "once per note and in the centre, also with Unison.");
    sub.addMenu (subOctave, "Octave", "How far below Osc 1 the sub-oscillator plays.");
    sub.addKnob (subMix, "Mix", "Sub-oscillator level, added to Osc 1 and Osc 2. 0 % = off; 100 % = as loud as Osc 1.");
    sub.addKnob (noiseMix, "Noise", "Noise added to the oscillators, through the same filter: breath, air, the tick of a pluck or the "
                                    "rattle of a snare. 0 % = off; a few percent is often enough.");

    auto& osc2 = addPanel (0, "Osc 2");
    auto& osc2WaveMenu = osc2.addWaveform (osc2Wave, osc2PulseWidth);
    osc2.dimUnless (osc2.addKnob (osc2PulseWidth, "PW", "Osc 2's pulse width (Pulse waveform only)."), osc2WaveMenu, Waveform::pulse);
    osc2.addKnob (osc2Octave, "Octave");
    osc2.addKnob (osc2Semi,   "Semi");
    osc2.addKnob (osc2Detune, "Detune");
    osc2.addKnob (osc2Mix,    "Mix");
    osc2.addKnob (osc2Ring,   "Ring", "Ring modulation: fades Osc 2 into Osc 1 times Osc 2, for bells and metallic sounds. "
                                      "Heard through Mix: turn it up too.");
    osc2.addKnob (osc2Fm,     "FM", "Osc 2 modulates Osc 1's frequency, from a slight edge to bells and growls. Heard on Osc 1, also with "
                                    "Mix at 0 %. Osc 2's Octave and Semi set the character.");
    osc2.addTitleSwitch (osc2Sync, "Sync", "Hard sync: Osc 2 starts its cycle over with every cycle of Osc 1. It then keeps Osc 1's pitch, and "
                                           "Octave, Semi and Detune change its tone instead. Heard through Mix.");

    auto& unison = addPanel (0, "Unison");
    unison.addMenu (unisonPhase, "Phase", "How the unison copies start each note. Random: each somewhere in its cycle, smooth and "
                                          "even (pads, supersaws). Same: all together, for a punchy attack and a solid low end "
                                          "(basses, plucks); detuned copies then drift apart.");
    unison.addKnob (unisonVoices, "Voices", "How many copies of the oscillators (each with its own filter) every note plays. "
                                            "Off = one, as on a normal synth. Applies from the next note.");
    unison.addKnob (unisonDetune, "Detune", "How far the unison copies are tuned apart: the outermost ones sit this many cents below "
                                            "and above the note.");
    unison.addKnob (unisonWidth, "Width", "How far the unison copies are spread across the stereo field. 0 % keeps them in the centre.");
    unison.addKnob (voiceSpread, "Spread", "Small fixed differences in pitch, cutoff and envelope times between the voices (and the "
                                           "unison copies), like the voices of an analog synth. 0 %: all identical.");
    unison.addKnob (voiceDrift, "Drift", "Lets every oscillator wander slowly out of tune and back, by itself, like a warm analog synth. "
                                         "At 100 %, up to 10 cents. 0 %: off.");

    // Row 2: the filter (Drive first: it comes before the filter), its envelope and the pitch envelope
    auto& filter = addPanel (1, "Filter");
    filter.addMenu (filterType, "Type");
    filter.addMenu (filterSlope, "Slope", "How steeply the filter cuts: 12 dB per octave is soft and open, 24 dB is steeper and rounder, "
                                          "like the classic analog synths.");
    filter.addKnob (filterDrive, "Drive", "Saturation before the filter. Harder notes drive harder.");
    filter.addKnob (cutoff, "Cutoff");
    filter.addKnob (resonance, "Resonance");
    filter.addKnob (filterKeyTrack, "Key Track", "How much the cutoff follows the note played: at 100 % it moves an octave with each octave, "
                                                 "so every note has the same tone. Middle C (C4) plays at the Cutoff knob's value.");
    filter.addKnob (filterVelocity, "Velocity", "How much softer notes close the filter. The Cutoff knob is where the hardest notes play.");

    auto& filterEnv = addPanel (1, "Filter Envelope");
    filterEnv.addMenu (filterEnvCurve, "Curve", "Linear: straight lines. Analog: falls fast right after the peak and then slows, like an "
                                                "analog synth's envelope; gives a filter sweep its bite.");
    filterEnv.addKnob (filterAttack,  "Attack");
    filterEnv.addKnob (filterDecay,   "Decay");
    filterEnv.addKnob (filterSustain, "Sustain");
    filterEnv.addKnob (filterRelease, "Release");
    filterEnv.addKnob (filterEnvAmount, "Amount", "How far the envelope moves the cutoff, in octaves. Negative values sweep it down.");

    auto& pitchEnv = addPanel (1, "Pitch Envelope");
    pitchEnv.addMenu (pitchEnvTarget, "Target", "What the envelope moves. Osc 1+2: the pitch of the whole note. Osc 2: only Osc 2, which with Sync on gives "
                                                "the classic sync sweep. FM: the FM knob (+48 st = all the way up).");
    pitchEnv.addKnob (pitchEnvAttack, "Attack", "How long the envelope takes to reach Amount. Off: each note starts there.");
    pitchEnv.addKnob (pitchEnvDecay, "Decay", "How long it then takes to fall back to the note.");
    pitchEnv.addKnob (pitchEnvAmount, "Amount", "How far the envelope moves the pitch, in semitones, up or down. With Attack off each note starts there and "
                                                "slides to its pitch: +24 with a short Decay gives an analog kick drum.");

    // Row 3: the amp envelope and the LFOs
    auto& ampEnv = addPanel (2, "Amp Envelope");
    ampEnv.addMenu (ampEnvCurve, "Curve", "Linear: straight lines. Analog: falls fast right after the peak and then slows, like an "
                                          "analog synth's envelope; plucks and basses sound snappier.");
    ampEnv.addKnob (attack,  "Attack");
    ampEnv.addKnob (decay,   "Decay");
    ampEnv.addKnob (sustain, "Sustain");
    ampEnv.addKnob (release, "Release");
    ampEnv.addKnob (ampVelocity, "Velocity", "How much velocity sets the volume. At 0 % every note plays at full level.");

    addLfoPanel ("LFO 1", { lfoShape,  lfoTarget,  lfoSync,  lfoRate,  lfoFadeIn,  lfoDepth,  lfoFree });
    addLfoPanel ("LFO 2", { lfo2Shape, lfo2Target, lfo2Sync, lfo2Rate, lfo2FadeIn, lfo2Depth, lfo2Free });

    // Row 4: how notes are played, the effects in the order they run, then the master volume
    auto& voice = addPanel (3, "Voice");
    voice.addMenu (voiceMode, "Mode", "Poly: chords. Mono: one note at a time. Legato: one note, and notes played "
                                      "while another key is held slide without a new attack");
    voice.addKnob (glide, "Glide");
    voice.addKnob (bendRange, "Bend", "Pitch wheel range, in semitones.");
    voice.addKnob (vibRate, "Vib Rate", "Speed of the vibrato the mod wheel adds.");

    // Chorus Rate and Depth do nothing in the fixed chorus modes
    auto& chorus = addPanel (3, "Chorus");
    auto& chorusModeMenu = chorus.addMenu (chorusMode, "Mode", "Classic: the Rate and Depth knobs set the sweep. I, II and I+II: the fixed modes of a classic "
                                                               "80s polysynth's chorus (slow, faster, fast and shallow), with its darker tone and wide stereo.");
    chorus.dimUnless (chorus.addKnob (chorusRate, "Rate"), chorusModeMenu, ChorusMode::classic);
    chorus.dimUnless (chorus.addKnob (chorusDepth, "Depth"), chorusModeMenu, ChorusMode::classic);
    chorus.addKnob (chorusMix, "Mix");

    auto& delay = addPanel (3, "Delay");
    delay.addMenu (delayMode, "Mode");
    auto& delaySyncMenu = delay.addMenu (delaySync, "Sync", "Off: the Time knob sets the echo time. A note length: echoes on the beat, following the "
                                                            "tempo (the DAW's, or 120 BPM in the standalone app). Up to 2 s.");
    delay.dimUnless (delay.addKnob (delayTime, "Time"), delaySyncMenu, SyncDivision::off);
    delay.addKnob (delayFeedback, "Feedback");
    delay.addKnob (delayTone, "Tone");
    delay.addKnob (delayMix, "Mix");

    auto& reverb = addPanel (3, "Reverb");
    reverb.addKnob (reverbSize, "Size");
    reverb.addKnob (reverbDamping, "Damping");
    reverb.addKnob (reverbMix, "Mix");

    addPanel (3, "Output").addKnob (gain, "Gain");
}

// Both LFO panels are the same
void NorthlightEditor::addLfoPanel (const juce::String& title, const LfoIDs& ids)
{
    auto& lfo = addPanel (2, title);
    lfo.addMenu (ids.shape, "Shape", "The LFO's movement. Random jumps to a new value each cycle, Smooth Rnd glides there.");
    lfo.addMenu (ids.target, "Target", "What the LFO moves. Osc 2 Pitch moves only Osc 2: with its Sync on, that sweeps the tone. "
                                       "FM moves the FM knob, Pan the sound from side to side. Two LFOs on the same target add up.");
    auto& syncMenu = lfo.addMenu (ids.sync, "Sync", "Off: the Rate knob sets the speed. A note length: one LFO cycle per note length, following the "
                                                    "tempo (the DAW's, or 120 BPM in the standalone app).", true);
    lfo.dimUnless (lfo.addKnob (ids.rate, "Rate"), syncMenu, SyncDivision::off);   // Sync replaces the Rate knob
    lfo.addKnob (ids.fadeIn, "Fade In", "How long the LFO takes to reach its Depth after a note starts, e.g. for vibrato that comes in late. "
                                        "Off: the full Depth at once.");
    lfo.addKnob (ids.depth, "Depth");
    lfo.addTitleSwitch (ids.free, "Free", "Off: the LFO starts over with each note. On: it runs on by itself, and all notes move together. "
                                          "With Sync on it then follows the DAW's beat.");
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
    for (auto* panel : panels)
        panel->update();
    arpeggiator.update();

    // The host can change the preset too (program change, loading a project)
    presetBar.refreshIfChanged();

    // Follow wheels moved on a hardware MIDI controller (but not while dragged on screen)
    if (! pitchWheel.isMouseButtonDown())
        pitchWheel.setValue (synthProcessor.getPitchWheel(), juce::dontSendNotification);

    if (! modWheel.isMouseButtonDown())
        modWheel.setValue (synthProcessor.getModWheel(), juce::dontSendNotification);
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

    // Wheel labels
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    for (auto [wheel, name] : { std::pair { &pitchWheel, "PITCH" }, std::pair { &modWheel, "MOD" } })
        g.drawText (name, wheel->getBounds().withY (wheel->getBottom()).withHeight (wheelLabelH).expanded (gap / 2, 0),
                    juce::Justification::centredBottom);
}

//==============================================================================
// The window was resized: scale the canvas to fit, and remember the scale
void NorthlightEditor::resized()
{
    const float scale = (float) getWidth() / (float) designWidth;
    canvas.setTransform (juce::AffineTransform::scale (scale));

    if (sizeRestored)
        synthProcessor.apvts.state.setProperty (scaleProperty, scale, nullptr);
}

// Lays out everything at the design size (once: scaling the window only changes the canvas's transform)
void NorthlightEditor::layOutCanvas()
{
    // Preset bar, centred in the header
    presetBar.setBounds (juce::Rectangle<int> (PresetBar::preferredWidth, PresetBar::preferredHeight)
                             .withCentre ({ designWidth / 2, headerH / 2 }));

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

    arpeggiator.setBounds (area.removeFromBottom (ArpeggiatorStrip::height));
    area.removeFromBottom (gap);

    // Panels, row by row from left to right. A row shorter than the longest shares the width left over evenly
    // among its panels (their controls stay centred), so no panel ends up much emptier than the others.
    for (size_t r = 0; r < numRows; ++r)
    {
        if (r > 0)
            area.removeFromTop (gap);

        auto row = area.removeFromTop (sectionH);
        const auto& panelsInRow = rows[r];

        int leftOver = row.getWidth() - ((int) panelsInRow.size() - 1) * gap;
        for (auto* panel : panelsInRow)
            leftOver -= panel->getPreferredWidth();

        for (size_t i = 0; i < panelsInRow.size(); ++i)
        {
            // The last panel takes the rounding remainder, so the row ends exactly at the right margin
            const int extra = i + 1 < panelsInRow.size() ? leftOver / (int) panelsInRow.size()
                                                        : leftOver - (int) (panelsInRow.size() - 1) * (leftOver / (int) panelsInRow.size());
            panelsInRow[i]->setBounds (row.removeFromLeft (panelsInRow[i]->getPreferredWidth() + extra));
            row.removeFromLeft (gap);
        }
    }
}
