#include "GUI/Panel.h"
#include "GUI/DarkLookAndFeel.h"
#include "Parameters.h"

Panel::Panel (juce::AudioProcessorValueTreeState& s, const juce::String& panelTitle)
    : state (s), title (panelTitle)
{
}

Knob& Panel::addKnob (const juce::String& paramID, const juce::String& name, const juce::String& tooltip)
{
    auto* knob = knobs.add (new Knob (state, paramID, name));
    if (tooltip.isNotEmpty())
        knob->setTooltip (tooltip);

    addAndMakeVisible (knob);
    columns.push_back ({ Column::Type::knob, knob, {}, -1 });
    return *knob;
}

Menu& Panel::addMenu (const juce::String& paramID, const juce::String& name, const juce::String& tooltip, bool newColumn)
{
    auto* menu = menus.add (new Menu (state, paramID, name));
    if (tooltip.isNotEmpty())
        menu->setTooltip (tooltip);

    addAndMakeVisible (menu);

    if (newColumn || columns.empty() || columns.back().type != Column::Type::menus)
        columns.push_back ({ Column::Type::menus, nullptr, {}, -1 });

    columns.back().menus.add (menu);
    return *menu;
}

Menu& Panel::addWaveform (const juce::String& waveParamID, const juce::String& widthParamID)
{
    auto* menu = menus.add (new Menu (state, waveParamID));
    addAndMakeVisible (menu);

    const int index = (int) pictures.size();
    pictures.push_back ({ menu, getRawParameter (state, widthParamID.toRawUTF8()), -1.0f, {} });
    columns.push_back ({ Column::Type::waveform, nullptr, { menu }, index });

    // A new waveform redraws its picture (and may dim the Width knob)
    menu->onChange = [this, index]
    {
        update();
        repaint (pictures[(size_t) index].area);
    };

    return *menu;
}

Switch& Panel::addTitleSwitch (const juce::String& paramID, const juce::String& name, const juce::String& tooltip)
{
    jassert (titleSwitch == nullptr);
    titleSwitch = std::make_unique<Switch> (state, paramID, name);
    titleSwitch->setTooltip (tooltip);
    addAndMakeVisible (*titleSwitch);
    return *titleSwitch;
}

void Panel::dimUnless (Knob& knob, Menu& menu, int activeChoice)
{
    dimRules.push_back ({ &knob, &menu, activeChoice });

    if (! menu.onChange)   // a waveform menu already updates
        menu.onChange = [this] { update(); };

    update();
}

int Panel::getColumnWidth (const Column& column)
{
    return column.type == Column::Type::menus ? menuWidth : Knob::width;
}

int Panel::getPreferredWidth() const
{
    int width = 2 * padding;
    for (const auto& column : columns)
        width += getColumnWidth (column);

    return width;
}

void Panel::update()
{
    for (const auto& rule : dimRules)
    {
        const bool isActive = rule.menu->getSelectedIndex() == rule.activeChoice;
        if (rule.knob->isEnabled() != isActive)
        {
            rule.knob->setEnabled (isActive);
            rule.knob->setAlpha (isActive ? 1.0f : 0.35f);
        }
    }

    // The pulse width can change from the host or a preset too: redraw the picture (only Pulse shows it)
    for (auto& picture : pictures)
    {
        if (picture.menu->getSelectedIndex() == Waveform::pulse && ! juce::exactlyEqual (picture.width->load(), picture.shownWidth))
        {
            picture.shownWidth = picture.width->load();
            repaint (picture.area);
        }
    }
}

//==============================================================================
void Panel::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds();
    const auto r = area.toFloat();
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Theme::outline);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    auto titleArea = area.reduced (padding, 0).withTop (area.getY() + 6).withHeight (titleH - 6);
    g.setColour (Theme::accent);
    g.fillEllipse (titleArea.removeFromLeft (6).withSizeKeepingCentre (6, 6).toFloat());
    titleArea.removeFromLeft (6);
    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText (title.toUpperCase(), titleArea, juce::Justification::centredLeft);

    for (const auto& picture : pictures)
        drawWaveform (g, picture);
}

void Panel::drawWaveform (juce::Graphics& g, const WaveformPicture& picture) const
{
    const auto r = picture.area.toFloat();
    const int waveform = picture.menu->getSelectedIndex();
    const float width  = picture.width->load();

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
void Panel::resized()
{
    if (titleSwitch != nullptr)
        titleSwitch->setBounds (getWidth() - padding - Switch::width, 4, Switch::width, titleH - 2);

    // The columns side by side, centred (matters for the last panel of a row, which can be wider)
    auto content = getLocalBounds().reduced (padding).withTrimmedTop (titleH);
    auto row = content.withSizeKeepingCentre (getPreferredWidth() - 2 * padding, content.getHeight());

    for (const auto& column : columns)
    {
        auto area = row.removeFromLeft (getColumnWidth (column));

        switch (column.type)
        {
            case Column::Type::knob:
                column.knob->setBounds (area);
                break;

            case Column::Type::menus:
            {
                // Each menu with its label above, stacked and centred in the column
                constexpr int spacing = 8;
                int height = (column.menus.size() - 1) * spacing;
                for (auto* menu : column.menus)
                    height += menu->getPreferredHeight();

                area = area.withSizeKeepingCentre (menuWidth - 8, height);

                for (auto* menu : column.menus)
                {
                    menu->setBounds (area.removeFromTop (menu->getPreferredHeight()));
                    area.removeFromTop (spacing);
                }
                break;
            }

            case Column::Type::waveform:
                // The picture with its menu underneath
                column.menus.getFirst()->setBounds (area.removeFromBottom (28));
                area.removeFromBottom (8);
                pictures[(size_t) column.picture].area = area.withTrimmedTop (4);
                break;
        }
    }
}
