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

    constexpr int lowestKey    = 36;   // C2
    constexpr int highestKey   = 96;   // C7
    constexpr int numWhiteKeys = 36;

    constexpr int sectionWidth (int numKnobs) { return numKnobs * knobW + 2 * pad; }

    constexpr int editorW = 2 * margin + oscW + sectionWidth (4) + sectionWidth (2) + sectionWidth (1) + 3 * gap;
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
SimpleSynthEditor::SimpleSynthEditor (SimpleSynthProcessor& p)
    : AudioProcessorEditor (p),
      attack    (p.apvts, "attack",    "Attack"),
      decay     (p.apvts, "decay",     "Decay"),
      sustain   (p.apvts, "sustain",   "Sustain"),
      release   (p.apvts, "release",   "Release"),
      cutoff    (p.apvts, "cutoff",    "Cutoff"),
      resonance (p.apvts, "resonance", "Resonance"),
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

    for (auto* knob : { &attack, &decay, &sustain, &release, &cutoff, &resonance, &gain })
        addAndMakeVisible (knob);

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
        startTimer (400);
}

SimpleSynthEditor::~SimpleSynthEditor()
{
    setLookAndFeel (nullptr);
}

void SimpleSynthEditor::timerCallback()
{
    stopTimer();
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

    drawSection (g, oscArea,    "Oscillator");
    drawSection (g, envArea,    "Envelope");
    drawSection (g, filterArea, "Filter");
    drawSection (g, outArea,    "Output");

    drawWaveform (g);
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

    // Keyboard at the bottom
    auto kb = area.removeFromBottom (keyboardH);
    keyboard.setBounds (kb);
    keyboard.setKeyWidth ((float) kb.getWidth() / (float) numWhiteKeys);
    area.removeFromBottom (gap);

    // Sections from left to right
    auto row = area.removeFromTop (sectionH);
    oscArea    = row.removeFromLeft (oscW);             row.removeFromLeft (gap);
    envArea    = row.removeFromLeft (sectionWidth (4)); row.removeFromLeft (gap);
    filterArea = row.removeFromLeft (sectionWidth (2)); row.removeFromLeft (gap);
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
    layoutKnobs (outArea,    { &gain });

    auto osc = content (oscArea);
    waveBox.setBounds (osc.removeFromBottom (28));
    osc.removeFromBottom (8);
    waveDisplay = osc.withTrimmedTop (4);
}
