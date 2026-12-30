#pragma once

#include "PluginProcessor.h"
#include "GUI/DarkLookAndFeel.h"
#include "GUI/PresetBar.h"
#include "GUI/Panel.h"
#include "GUI/ArpeggiatorStrip.h"
#include "GUI/Wheel.h"

//==============================================================================
class NorthlightEditor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit NorthlightEditor (NorthlightProcessor&);
    ~NorthlightEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Everything is laid out at the design size (designWidth x designHeight) on this canvas, which is then
    // scaled to the window: dragging the window's corner makes everything bigger or smaller together.
    struct Canvas : public juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };

    void timerCallback() override;
    void createPanels();
    Panel& addPanel (size_t row, const juce::String& title);

    struct LfoIDs { const char *shape, *target, *sync, *rate, *fadeIn, *depth, *free; };
    void addLfoPanel (const juce::String& title, const LfoIDs&);

    void layOutCanvas();
    void paintCanvas (juce::Graphics&);
    void parentHierarchyChanged() override;
    void restoreKeyboardFocus();

    DarkLookAndFeel lookAndFeel;   // first: must outlive all components

    NorthlightProcessor& synthProcessor;
    Canvas canvas;
    juce::TooltipWindow tooltipWindow { this, 600 };   // shows setTooltip() texts on hover

    PresetBar presetBar;   // in the header
    juce::Image appIcon;   // next to the title, and in the standalone window's title bar

    // The panels (Osc 1, Filter, ...) in four rows, left to right. A row narrower than the longest one shares the
    // width left over among its panels.
    static constexpr size_t numRows = 4;

    juce::OwnedArray<Panel> panels;
    std::array<std::vector<Panel*>, numRows> rows;

    ArpeggiatorStrip arpeggiator;   // below the panels, above the keyboard
    Wheel pitchWheel { true }, modWheel { false };
    juce::MidiKeyboardComponent keyboard;

    const bool isStandalone;
    bool sizeRestored = false;   // the window has its saved size: from now on, resizing saves the scale
    int focusCountdown = 0;   // timer ticks until the keyboard grabs focus (standalone only)

    // The design size: everything is laid out at this size, then scaled to the window. Set by the panels' widths.
    int designWidth = 0, designHeight = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthlightEditor)
};
