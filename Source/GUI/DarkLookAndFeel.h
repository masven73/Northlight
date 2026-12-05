#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Colour palette for the whole GUI
namespace Theme
{
    inline const juce::Colour background { 0xff15171c };
    inline const juce::Colour header     { 0xff101216 };
    inline const juce::Colour panel      { 0xff1f2229 };
    inline const juce::Colour outline    { 0xff2e333d };
    inline const juce::Colour text       { 0xffd7dce4 };
    inline const juce::Colour dimText    { 0xff8a93a3 };
    inline const juce::Colour accent     { 0xff3ec8e0 };
}

//==============================================================================
// Dark theme: custom rotary knobs, everything else via colours on LookAndFeel_V4
class DarkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DarkLookAndFeel()
    {
        using namespace juce;

        setColour (ResizableWindow::backgroundColourId,   Theme::background);
        setColour (Label::textColourId,                   Theme::dimText);

        setColour (Slider::textBoxTextColourId,           Theme::text);
        setColour (Slider::textBoxOutlineColourId,        Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId,     Colours::transparentBlack);
        setColour (Slider::rotarySliderFillColourId,      Theme::accent);
        setColour (Slider::rotarySliderOutlineColourId,   Theme::outline);

        setColour (ComboBox::backgroundColourId,          Theme::background);
        setColour (ComboBox::outlineColourId,             Theme::outline);
        setColour (ComboBox::textColourId,                Theme::text);
        setColour (ComboBox::arrowColourId,               Theme::accent);

        setColour (TextButton::buttonColourId,            Theme::background);
        setColour (TextButton::buttonOnColourId,          Theme::accent);
        setColour (TextButton::textColourOffId,           Theme::text);
        setColour (TextButton::textColourOnId,            Theme::background);

        setColour (PopupMenu::backgroundColourId,            Theme::panel);
        setColour (PopupMenu::textColourId,                  Theme::text);
        setColour (PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.25f));
        setColour (PopupMenu::highlightedTextColourId,       Colours::white);
    }

    //==============================================================================
    // Menus: a smaller font and a slim arrow area (JUCE's default keeps 30 px for the arrow),
    // so choices like "Pulse Width" (63 px in Verdana at 13 px) fit in the editor's 96 px menus.
    static constexpr float menuFontHeight = 13.0f;
    static constexpr int   menuArrowWidth = 18;

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions (menuFontHeight));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 6 - menuArrowWidth, box.getHeight() - 2);
        label.setBorderSize (juce::BorderSize<int> (0));
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (0.9f);   // squeeze a little before cutting text off
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace juce;

        const auto bounds = Rectangle<int> (width, height).toFloat().reduced (0.5f);
        g.setColour (box.findColour (ComboBox::backgroundColourId));
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (box.findColour (box.hasKeyboardFocus (true) ? ComboBox::focusedOutlineColourId : ComboBox::outlineColourId));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

        // Small chevron, centred in the arrow area
        const auto arrowArea = Rectangle<float> ((float) (width - menuArrowWidth), 0.0f, (float) menuArrowWidth - 4.0f, (float) height);
        const auto c = arrowArea.getCentre();
        Path chevron;
        chevron.startNewSubPath (c.x - 4.0f, c.y - 2.0f);
        chevron.lineTo (c.x, c.y + 2.0f);
        chevron.lineTo (c.x + 4.0f, c.y - 2.0f);
        g.setColour (box.findColour (ComboBox::arrowColourId).withAlpha (box.isEnabled() ? 1.0f : 0.3f));
        g.strokePath (chevron, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    //==============================================================================
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override
    {
        using namespace juce;

        const auto bounds = Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const auto centre = bounds.getCentre();
        const auto lineW  = 4.0f;
        const auto arcR   = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - lineW * 0.5f;
        const auto angle  = startAngle + sliderPos * (endAngle - startAngle);
        const PathStrokeType stroke (lineW, PathStrokeType::curved, PathStrokeType::rounded);

        // Track (full range)
        Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (Theme::outline);
        g.strokePath (track, stroke);

        // Value (from start to current position)
        if (sliderPos > 0.0f)
        {
            Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
            g.setColour (Theme::accent);
            g.strokePath (value, stroke);
        }

        // Knob body
        const auto bodyR = arcR - lineW - 3.0f;
        const auto body  = Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (centre);
        g.setGradientFill (ColourGradient (Theme::panel.brighter (0.25f), body.getTopLeft(),
                                           Theme::panel.darker (0.2f),    body.getBottomRight(), false));
        g.fillEllipse (body);
        g.setColour (Theme::outline);
        g.drawEllipse (body, 1.0f);

        // Pointer
        g.setColour (Theme::text);
        g.drawLine ({ centre.getPointOnCircumference (bodyR * 0.3f, angle),
                      centre.getPointOnCircumference (bodyR * 0.85f, angle) }, 2.5f);
    }
};
