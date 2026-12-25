#pragma once
#include "PluginProcessor.h"

class BrokeboyEditor : public juce::AudioProcessorEditor
{
public:
    explicit BrokeboyEditor (BrokeboyProcessor&);
    void paint (juce::Graphics&) override;

private:
    BrokeboyProcessor& processor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrokeboyEditor)
};
