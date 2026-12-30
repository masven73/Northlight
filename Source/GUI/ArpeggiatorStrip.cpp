#include "GUI/ArpeggiatorStrip.h"
#include "GUI/DarkLookAndFeel.h"
#include "Parameters.h"

namespace
{
    constexpr int padding    = 10;
    constexpr int titleWidth = 130;
    constexpr int nameGap    = 8;     // between a name and its control
    constexpr int itemGap    = 32;    // between the controls
    constexpr float dimmed   = 0.35f;
}

ArpeggiatorStrip::ValueSlider::ValueSlider (juce::AudioProcessorValueTreeState& state, const juce::String& paramID)
    : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight),
      attachment (state, paramID, *this)
{
    setTextBoxStyle (juce::Slider::TextBoxRight, true, 56, 20);
    setColour (juce::Slider::trackColourId,      Theme::accent);
    setColour (juce::Slider::backgroundColourId, Theme::outline);
    setColour (juce::Slider::thumbColourId,      Theme::text);

    if (auto* param = state.getParameter (paramID))
        setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

ArpeggiatorStrip::ArpeggiatorStrip (juce::AudioProcessorValueTreeState& state)
    : on    (state, ParamID::arpOn,   "On"),
      hold  (state, ParamID::arpHold, "Hold"),
      mode  (state, ParamID::arpMode),
      range (state, ParamID::arpRange),
      sync  (state, ParamID::arpSync),
      rate  (state, ParamID::arpRate),
      gate  (state, ParamID::arpGate)
{
    on.setTooltip ("Plays the keys you hold one at a time.");
    hold.setTooltip ("Keeps playing when you let go of the keys, until you play new ones, switch Hold off or stop the DAW. "
                     "The sustain pedal does the same.");
    mode.setTooltip ("The order the keys are played in: from the lowest up, from the highest down, up and then down, or at random.");
    range.setTooltip ("How many octaves the pattern covers: the keys you hold, then the same notes one and two octaves higher.");
    sync.setTooltip ("Off: the Rate slider sets the speed. A note length: one step per note length, following the tempo (the DAW's, "
                     "or 120 BPM in the standalone app), and on the beat while the DAW plays.");
    rate.setTooltip ("Steps per second, when Sync is off.");
    gate.setTooltip ("How long each note lasts. At 100 % it lasts until the next one: with Voice Mode on Legato, the notes "
                     "then flow into each other, with Glide too.");

    items = { { {},      &on,    0,  58,  20, {} },
              { {},      &hold,  0,  68,  20, {} },
              { "Mode",  &mode,  38, 100, Menu::boxHeight, {} },
              { "Range", &range, 42, 80,  Menu::boxHeight, {} },
              { "Sync",  &sync,  34, 80,  Menu::boxHeight, {} },
              { "Rate",  &rate,  32, 0,   Menu::boxHeight, {} },
              { "Gate",  &gate,  34, 0,   Menu::boxHeight, {} } };

    for (auto& item : items)
        addAndMakeVisible (item.control);

    sync.onChange = [this] { update(); };
    update();
}

void ArpeggiatorStrip::update()
{
    const bool rateIsUsed = sync.getSelectedIndex() == SyncDivision::off;
    if (rate.isEnabled() != rateIsUsed)
    {
        rate.setEnabled (rateIsUsed);
        rate.setAlpha (rateIsUsed ? 1.0f : dimmed);
        repaint();
    }
}

void ArpeggiatorStrip::paint (juce::Graphics& g)
{
    // The same look as a Panel, with the title to the left instead of on top
    const auto r = getLocalBounds().toFloat();
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Theme::outline);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    auto titleArea = getLocalBounds().withTrimmedLeft (padding).withWidth (titleWidth);
    g.setColour (Theme::accent);
    g.fillEllipse (titleArea.removeFromLeft (6).withSizeKeepingCentre (6, 6).toFloat());
    titleArea.removeFromLeft (6);
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("ARPEGGIATOR", titleArea, juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    for (const auto& item : items)
    {
        g.setColour (Theme::dimText.withMultipliedAlpha (item.control->isEnabled() ? 1.0f : dimmed));
        g.drawText (item.name, item.nameArea, juce::Justification::centredRight);
    }
}

void ArpeggiatorStrip::resized()
{
    auto row = getLocalBounds().reduced (padding, 0);
    row.removeFromLeft (titleWidth);

    // The sliders share what the other controls leave
    int leftOver = row.getWidth() - ((int) items.size() - 1) * itemGap;
    int numSliders = 0;
    for (const auto& item : items)
    {
        leftOver -= item.width + (item.nameWidth > 0 ? item.nameWidth + nameGap : 0);
        numSliders += item.width == 0 ? 1 : 0;
    }

    for (auto& item : items)
    {
        if (item.nameWidth > 0)
        {
            item.nameArea = row.removeFromLeft (item.nameWidth);
            row.removeFromLeft (nameGap);
        }

        const int width = item.width > 0 ? item.width : leftOver / numSliders;
        item.control->setBounds (row.removeFromLeft (width).withSizeKeepingCentre (width, item.height));
        row.removeFromLeft (itemGap);
    }
}
