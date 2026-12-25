#pragma once
#include "Theme.h"

// Fat arc knobs and pill switches. A component's accent comes from
// Slider::rotarySliderFillColourId / ToggleButton::tickColourId.
class BrokeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BrokeLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label&) override { return Theme::font (13.0f); }
};
