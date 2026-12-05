#include "GUI/Wheel.h"
#include "GUI/DarkLookAndFeel.h"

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
