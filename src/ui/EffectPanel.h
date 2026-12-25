#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

// One effect's controls: big main knobs on top, an optional advanced row below.
class EffectPanel : public juce::Component, private juce::Timer
{
public:
    struct Control
    {
        const char* paramId;
        const char* label;
        bool isSwitch = false;
        const char* altParamId = nullptr;   // shown instead of paramId while switchParamId is on
        const char* switchParamId = nullptr;
    };

    EffectPanel (BrokeboyProcessor&, int slot, std::vector<Control> main, std::vector<Control> advanced);
    void setAdvancedVisible (bool);
    bool isAdvancedVisible() const { return advancedButton.getToggleState(); }
    std::function<void (bool)> onAdvancedChanged;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Widget
    {
        Control spec;
        juce::Label label;
        std::unique_ptr<juce::Slider> slider, altSlider;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtt, altAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> toggleAtt;
    };

    void timerCallback() override;
    std::unique_ptr<Widget> makeWidget (const Control&, bool big);
    void layoutRow (std::vector<std::unique_ptr<Widget>>&, juce::Rectangle<int>, int knobSize);
    void updateSwaps();

    BrokeboyProcessor& processor;
    const int slot;
    const juce::Colour colour;
    std::vector<std::unique_ptr<Widget>> mainWidgets, advancedWidgets;
    juce::ToggleButton advancedButton { "ADVANCED" };
    juce::Rectangle<int> advancedArea;
};
