#include "GUI/Switch.h"
#include "GUI/DarkLookAndFeel.h"

Switch::Switch (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& name)
    : juce::Button (name)
{
    setClickingTogglesState (true);
    setMouseClickGrabsKeyboardFocus (false);   // the computer keyboard keeps playing notes in the standalone app
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramID, *this);
}

void Switch::paintButton (juce::Graphics& g, bool isHighlighted, bool)
{
    const bool switchedOn = getToggleState();
    auto area = getLocalBounds();

    // The switch itself: a rounded track with a round thumb, to the right when on
    const auto track = area.removeFromRight (28).withSizeKeepingCentre (26, 14).toFloat();
    g.setColour (switchedOn ? Theme::accent : Theme::background);
    g.fillRoundedRectangle (track, track.getHeight() * 0.5f);
    g.setColour (switchedOn || isHighlighted ? Theme::accent : Theme::dimText.withAlpha (0.6f));
    g.drawRoundedRectangle (track.reduced (0.5f), track.getHeight() * 0.5f, 1.0f);

    const auto thumb = track.reduced (3.0f);
    g.setColour (switchedOn ? Theme::background : Theme::dimText);
    g.fillEllipse ((switchedOn ? thumb.withLeft (thumb.getRight() - thumb.getHeight()) : thumb.withWidth (thumb.getHeight())));

    g.setColour (switchedOn || isHighlighted ? Theme::text : Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText (getName(), area.withTrimmedRight (6), juce::Justification::centredRight);
}
