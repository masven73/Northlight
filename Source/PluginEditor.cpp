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
    constexpr int oscW         = 150;
    constexpr int keyboardH    = 90;
    constexpr int wheelW       = 30;
    constexpr int wheelLabelH  = 16;

    constexpr int lowestKey    = 36;   // C2
    constexpr int highestKey   = 96;   // C7
    constexpr int numWhiteKeys = 36;

    constexpr int sectionWidth (int numKnobs) { return numKnobs * knobW + 2 * pad; }

    constexpr int editorW = 2 * margin + oscW + sectionWidth (4) + sectionWidth (2) + sectionWidth (2) + sectionWidth (1) + 4 * gap;
    constexpr int editorH = headerH + margin + sectionH + gap + keyboardH + margin;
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
      attack   (p.apvts, "attack",    "Attack"),
      decay     (p.apvts, "decay",     "Decay"),
      sustain   (p.apvts, "sustain",   "Sustain"),
      release   (p.apvts, "release",   "Release"),
      cutoff    (p.apvts, "cutoff",    "Cutoff"),
      resonance (p.apvts, "resonance", "Resonance"),
      bendRange (p.apvts, "bendRange", "Bend"),
      vibRate   (p.apvts, "vibRate",   "Vib Rate"),
      gain      (p.apvts, "gain",      "Gain"),
      keyboard  (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    // Waveform: choices are taken from the parameter so they always match
    if (auto* wave = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("wave")))
        waveBox.addItemList (wave->choices, 1);

    waveBox.setJustificationType (juce::Justification::centred);
    waveBox.onChange = [this] { repaint (waveDisplay); };
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "wave", waveBox);
    addAndMakeVisible (waveBox);

    for (auto* knob : { &attack, &decay, &sustain, &release, &cutoff, &resonance, &bendRange, &vibRate, &gain })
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
    if (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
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

    // Follow wheels moved on a hardware MIDI controller (but not while dragged on screen)
    if (! pitchWheel.isMouseButtonDown())
        pitchWheel.setValue (synthProcessor.getPitchWheel(), juce::dontSendNotification);

    if (! modWheel.isMouseButtonDown())
        modWheel.setValue (synthProcessor.getModWheel(), juce::dontSendNotification);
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

    drawSection (g, oscArea,    "Oscillator");
    drawSection (g, envArea,    "Envelope");
    drawSection (g, filterArea, "Filter");
    drawSection (g, wheelsArea, "Wheels");
    drawSection (g, outArea,    "Output");

    drawWaveform (g);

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

void SimpleSynthEditor::drawWaveform (juce::Graphics& g) const
{
    const auto r = waveDisplay.toFloat();
    g.setColour (Theme::background);
    g.fillRoundedRectangle (r, 6.0f);

    // Two cycles of the selected waveform
    const int waveform = waveBox.getSelectedItemIndex();
    const int numPoints = 200;
    const auto midY = r.getCentreY();
    const auto amp  = r.getHeight() * 0.35f;

    juce::Path path;
    for (int i = 0; i <= numPoints; ++i)
    {
        const auto t     = (float) i / (float) numPoints;
        const auto phase = std::fmod (t * 2.0f, 1.0f);

        float v = 0.0f;
        switch (waveform)
        {
            case 0:  v = std::sin (juce::MathConstants<float>::twoPi * phase); break;
            case 1:  v = 2.0f * phase - 1.0f;                                  break;
            default: v = phase < 0.5f ? 1.0f : -1.0f;                          break;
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

    // Sections from left to right
    auto row = area.removeFromTop (sectionH);
    oscArea    = row.removeFromLeft (oscW);             row.removeFromLeft (gap);
    envArea    = row.removeFromLeft (sectionWidth (4)); row.removeFromLeft (gap);
    filterArea = row.removeFromLeft (sectionWidth (2)); row.removeFromLeft (gap);
    wheelsArea = row.removeFromLeft (sectionWidth (2)); row.removeFromLeft (gap);
    outArea    = row;

    auto content = [] (juce::Rectangle<int> section) { return section.reduced (pad).withTrimmedTop (titleH); };

    auto layoutKnobs = [&] (juce::Rectangle<int> section, std::initializer_list<Knob*> knobs)
    {
        auto r = content (section);
        for (auto* knob : knobs)
            knob->setBounds (r.removeFromLeft (knobW));
    };

    layoutKnobs (envArea,    { &attack, &decay, &sustain, &release });
    layoutKnobs (filterArea, { &cutoff, &resonance });
    layoutKnobs (wheelsArea, { &bendRange, &vibRate });
    layoutKnobs (outArea,    { &gain });

    auto osc = content (oscArea);
    waveBox.setBounds (osc.removeFromBottom (28));
    osc.removeFromBottom (8);
    waveDisplay = osc.withTrimmedTop (4);
}
