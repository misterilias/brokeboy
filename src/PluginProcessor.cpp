#include "PluginProcessor.h"
#include "PluginEditor.h"

BrokeboyProcessor::BrokeboyProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void BrokeboyProcessor::prepareToPlay (double, int) {}

bool BrokeboyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void BrokeboyProcessor::processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) {}

juce::AudioProcessorEditor* BrokeboyProcessor::createEditor() { return new BrokeboyEditor (*this); }

void BrokeboyProcessor::getStateInformation (juce::MemoryBlock&) {}
void BrokeboyProcessor::setStateInformation (const void*, int) {}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BrokeboyProcessor(); }
