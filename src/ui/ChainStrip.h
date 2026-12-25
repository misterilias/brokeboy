#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
#include <functional>

// The row of four effect tiles, in processing order.
// Click a tile to edit it, click its square to switch it on/off, drag it to reorder.
class ChainStrip : public juce::Component, private juce::Timer
{
public:
    explicit ChainStrip (BrokeboyProcessor&);
    std::function<void (int slot)> onSelect;
    void setSelected (int slot) { selected = slot; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override { repaint(); }
    juce::Rectangle<float> tileBounds (int position) const;
    juce::Rectangle<float> powerBounds (juce::Rectangle<float> tile) const;
    int positionAt (float x) const;
    bool isOn (int slot) const;
    void drawTile (juce::Graphics&, int slot, juce::Rectangle<float>);

    BrokeboyProcessor& processor;
    int selected = SlotDelay;
    int dragFrom = -1;
    float dragOffset = 0.0f, dragX = 0.0f;
    bool dragging = false;
};
