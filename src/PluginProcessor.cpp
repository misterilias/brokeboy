#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Params.h"

BrokeboyProcessor::BrokeboyProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Brokeboy", createParameterLayout())
{
    for (int s = 0; s < NumSlots; ++s) slotOnParam[s] = apvts.getRawParameterValue (ParamIDs::slotOn[s]);
    outParam = apvts.getRawParameterValue (ParamIDs::masterOut);
    apvts.state.setProperty ("order", juce::String (ChainOrder().toString()), nullptr);
}

void BrokeboyProcessor::setOrder (ChainOrder o)
{
    if (! o.isValid()) o = {};
    orderPacked.store (o.pack());
    apvts.state.setProperty ("order", juce::String (o.toString()), nullptr);
}

void BrokeboyProcessor::prepareToPlay (double sampleRate, int)
{
    const int ch = std::max (1, getTotalNumOutputChannels());
    dry.setSize (2, maxChunk);
    temp.setSize (2, maxChunk);
    delay.prepare (sampleRate, maxChunk, ch);
    updateDelayParams();

    activeOrder = getOrder();
    orderFade.reset (sampleRate, 0.01, 1.0f);
    for (int s = 0; s < NumSlots; ++s) slotGain[s].reset (sampleRate, 0.02, slotOnParam[s]->load() > 0.5f ? 1.0f : 0.0f);
    outGain.reset (sampleRate, 0.03, juce::Decibels::decibelsToGain (outParam->load()));
}

bool BrokeboyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void BrokeboyProcessor::updateDelayParams()
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    TapeDelayParams p;
    const auto div = (Division) juce::jlimit (0, (int) divisionNames.size() - 1, (int) v (ParamIDs::delayDiv));
    p.timeSeconds = v (ParamIDs::delayFree) > 0.5f ? v (ParamIDs::delayMs) / 1000.0 : divisionSeconds (div, bpm);
    p.feedback = v (ParamIDs::delayFeedback) / 100.0f;
    p.dirt = v (ParamIDs::delayDirt) / 100.0f;
    p.mix = v (ParamIDs::delayMix) / 100.0f;
    p.wobble = v (ParamIDs::delayWobble) / 100.0f;
    p.lowCutHz = v (ParamIDs::delayLowCut);
    p.highCutHz = v (ParamIDs::delayHighCut);
    p.duck = v (ParamIDs::delayDuck) / 100.0f;
    p.pingPong = v (ParamIDs::delayPingPong) > 0.5f;
    delay.setParams (p);
}

void BrokeboyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = std::min (2, std::min (getTotalNumInputChannels(), buffer.getNumChannels()));
    for (int c = numCh; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, buffer.getNumSamples());
    if (numCh == 0) return;

    bpm = 120.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;
    updateDelayParams();

    for (int s = 0; s < NumSlots; ++s) slotGain[s].setTarget (slotOnParam[s]->load() > 0.5f ? 1.0f : 0.0f);
    outGain.setTarget (juce::Decibels::decibelsToGain (outParam->load()));

    for (int pos = 0; pos < buffer.getNumSamples(); pos += maxChunk)
    {
        const int n = std::min (maxChunk, buffer.getNumSamples() - pos);
        float* ptrs[2] = { buffer.getWritePointer (0, pos), numCh > 1 ? buffer.getWritePointer (1, pos) : nullptr };
        processChunk (ptrs, numCh, n);
    }
}

void BrokeboyProcessor::processChunk (float* const* ch, int numCh, int n)
{
    // A new order fades the chain out to dry, swaps, then fades back in.
    const ChainOrder wanted = getOrder();
    if (wanted != activeOrder) orderFade.setTarget (0.0f);

    for (int c = 0; c < numCh; ++c) dry.copyFrom (c, 0, ch[c], n);

    for (int idx = 0; idx < NumSlots; ++idx)
    {
        const int slot = activeOrder.slots[(size_t) idx];
        auto& g = slotGain[slot];
        if (! g.isSmoothing() && g.current() == 0.0f)
        {
            if (slot == SlotDelay && ! delayCleared) { delay.reset(); delayCleared = true; } // switching on starts clean
            continue;
        }

        for (int c = 0; c < numCh; ++c) temp.copyFrom (c, 0, ch[c], n);
        float* t[2] = { temp.getWritePointer (0), temp.getWritePointer (1) };
        if (slot == SlotDelay) { delay.process (t, numCh, n); delayCleared = false; }
        // Saturate, Pitch and Crush arrive in later releases: they pass audio through.

        for (int i = 0; i < n; ++i)
        {
            const float gv = g.next();
            for (int c = 0; c < numCh; ++c) ch[c][i] += gv * (t[c][i] - ch[c][i]);
        }
    }

    for (int i = 0; i < n; ++i)
    {
        const float f = orderFade.next();
        const float o = outGain.next();
        for (int c = 0; c < numCh; ++c)
        {
            const float d = dry.getSample (c, i);
            ch[c][i] = (d + f * (ch[c][i] - d)) * o;
        }
        if (f == 0.0f && wanted != activeOrder)
        {
            activeOrder = wanted; // takes effect from the next chunk; chain is silent-to-dry now
            orderFade.setTarget (1.0f);
        }
    }
}

juce::AudioProcessorEditor* BrokeboyProcessor::createEditor() { return new BrokeboyEditor (*this); }

void BrokeboyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("order", juce::String (getOrder().toString()), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BrokeboyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (state);
            setOrder (ChainOrder::parse (state.getProperty ("order", "0,1,2,3").toString().toStdString()));
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BrokeboyProcessor(); }
