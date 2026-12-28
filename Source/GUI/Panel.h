#pragma once

#include "GUI/Knob.h"
#include "GUI/Menu.h"
#include "GUI/Switch.h"

//==============================================================================
// One titled section of the editor (Osc 1, Filter, Delay, ...): it owns its controls, draws its background and
// title, and lays its controls out as columns from left to right, centred in the panel:
//   - a knob (Knob::width wide);
//   - a column of menus, each with its label above, stacked and centred vertically (menuWidth wide);
//   - an oscillator's waveform picture with its menu underneath (Knob::width wide).
// It also dims the knobs that do nothing with the current settings (dimUnless). Sizes are the editor's design
// size: the editor scales everything together.
class Panel : public juce::Component
{
public:
    Panel (juce::AudioProcessorValueTreeState& state, const juce::String& title);

    static constexpr int padding   = 10;
    static constexpr int titleH    = 22;
    static constexpr int menuWidth = Knob::width + 20;   // wider than a knob, so the longest choices fit

    // Each add puts a new column to the right of the last one
    Knob& addKnob (const juce::String& paramID, const juce::String& name, const juce::String& tooltip = {});

    // A menu goes under the previous one when the last column is a menu column, unless newColumn is true
    Menu& addMenu (const juce::String& paramID, const juce::String& name, const juce::String& tooltip = {},
                   bool newColumn = false);

    // The picture shows the waveform chosen in the menu, with the pulse width from widthParamID
    Menu& addWaveform (const juce::String& waveParamID, const juce::String& widthParamID);

    // An on/off switch at the right end of the title line (one per panel; it takes no column)
    Switch& addTitleSwitch (const juce::String& paramID, const juce::String& name, const juce::String& tooltip);

    // The knob is dimmed (and can't be turned) unless the menu shows activeChoice
    void dimUnless (Knob& knob, Menu& menu, int activeChoice);

    int getPreferredWidth() const;

    // Called regularly by the editor: follows changes from the host or a preset (dimmed knobs, waveform pictures)
    void update();

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Column
    {
        enum class Type { knob, menus, waveform } type;
        Knob* knob = nullptr;
        juce::Array<Menu*> menus;   // menus, or the waveform's menu
        int picture = -1;           // index into pictures
    };

    struct WaveformPicture
    {
        Menu* menu = nullptr;
        std::atomic<float>* width = nullptr;
        float shownWidth = -1.0f;   // the pulse width the picture was last drawn with
        juce::Rectangle<int> area;
    };

    struct DimRule
    {
        Knob* knob;
        Menu* menu;
        int activeChoice;
    };

    static int getColumnWidth (const Column&);
    void drawWaveform (juce::Graphics&, const WaveformPicture&) const;

    juce::AudioProcessorValueTreeState& state;
    const juce::String title;

    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Menu> menus;
    std::unique_ptr<Switch> titleSwitch;
    std::vector<Column> columns;
    std::vector<WaveformPicture> pictures;
    std::vector<DimRule> dimRules;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Panel)
};
