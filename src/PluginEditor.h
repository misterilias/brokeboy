#pragma once
#include "PluginProcessor.h"
#include "ui/BrokeLookAndFeel.h"
#include "ui/ChainStrip.h"
#include "ui/EffectPanel.h"

class BrokeboyEditor : public juce::AudioProcessorEditor
{
public:
    explicit BrokeboyEditor (BrokeboyProcessor&);
    ~BrokeboyEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void selectSlot (int slot);
    void setAdvancedVisible (bool);

private:
    BrokeboyProcessor& processor;
    BrokeLookAndFeel lookAndFeel;
    ChainStrip chain;
    std::unique_ptr<EffectPanel> panels[NumSlots];
    juce::Slider outKnob { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label outLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAtt;
    int selected = SlotDelay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrokeboyEditor)
};
