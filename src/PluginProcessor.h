#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/ChainOrder.h"
#include "dsp/Smoother.h"
#include "dsp/TapeDelay.h"
#include <atomic>

class BrokeboyProcessor : public juce::AudioProcessor
{
public:
    BrokeboyProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Brokeboy"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Effect order. Call from the message thread (the window); audio picks it up safely.
    ChainOrder getOrder() const { return ChainOrder::unpack (orderPacked.load()); }
    void setOrder (ChainOrder);

    juce::AudioProcessorValueTreeState apvts;

private:
    void processChunk (float* const* ch, int numCh, int n);
    void updateDelayParams();

    static constexpr int maxChunk = 1024;
    std::atomic<uint32_t> orderPacked { ChainOrder().pack() };
    ChainOrder activeOrder;           // what the audio thread is running now
    Smoother orderFade;               // 1 = chain audible, 0 = dry (used while swapping order)
    Smoother slotGain[NumSlots];      // per-effect on/off crossfade
    Smoother outGain;

    TapeDelay delay;
    bool delayCleared = false;
    juce::AudioBuffer<float> dry, temp;
    double bpm = 120.0;

    std::atomic<float>* slotOnParam[NumSlots] {};
    std::atomic<float>* outParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrokeboyProcessor)
};
