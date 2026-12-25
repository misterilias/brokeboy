#include "PluginEditor.h"

BrokeboyEditor::BrokeboyEditor (BrokeboyProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    setSize (820, 460);
}

void BrokeboyEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff0e0e12)); }
