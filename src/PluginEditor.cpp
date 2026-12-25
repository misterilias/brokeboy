#include "PluginEditor.h"
#include "Params.h"

BrokeboyEditor::BrokeboyEditor (BrokeboyProcessor& p) : AudioProcessorEditor (p), processor (p), chain (p)
{
    setLookAndFeel (&lookAndFeel);
    using C = EffectPanel::Control;
    using namespace ParamIDs;

    panels[SlotDelay] = std::make_unique<EffectPanel> (p, SlotDelay,
        std::vector<C> { { delayDiv, "TIME", false, delayMs, delayFree },
                         { delayFeedback, "FEEDBACK" }, { delayDirt, "DIRT" }, { delayMix, "MIX" } },
        std::vector<C> { { delayFree, "FREE TIME", true }, { delayPingPong, "PING-PONG", true },
                         { delayWobble, "WOBBLE" }, { delayLowCut, "LOW CUT" },
                         { delayHighCut, "HIGH CUT" }, { delayDuck, "DUCK" } });
    for (int s = SlotSaturate; s < NumSlots; ++s)
        panels[s] = std::make_unique<EffectPanel> (p, s, std::vector<C> {}, std::vector<C> {});

    for (auto& panel : panels)
    {
        addChildComponent (*panel);
        panel->onAdvancedChanged = [this] (bool shown) { setAdvancedVisible (shown); };
    }

    chain.onSelect = [this] (int slot) { selectSlot (slot); };
    addAndMakeVisible (chain);

    outKnob.setColour (juce::Slider::rotarySliderFillColourId, Theme::text);
    outKnob.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    outKnob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    outKnob.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    addAndMakeVisible (outKnob);
    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, masterOut, outKnob);
    outLabel.setText ("OUT", juce::dontSendNotification);
    outLabel.setJustificationType (juce::Justification::centred);
    outLabel.setFont (Theme::font (13.0f));
    addAndMakeVisible (outLabel);

    selectSlot (SlotDelay);
    setSize (820, 460);
}

BrokeboyEditor::~BrokeboyEditor() { setLookAndFeel (nullptr); }

void BrokeboyEditor::selectSlot (int slot)
{
    selected = juce::jlimit (0, NumSlots - 1, slot);
    for (int s = 0; s < NumSlots; ++s) panels[s]->setVisible (s == selected);
    chain.setSelected (selected);
}

void BrokeboyEditor::setAdvancedVisible (bool shown)
{
    for (auto& panel : panels) panel->setAdvancedVisible (shown);
}

void BrokeboyEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);
    auto title = getLocalBounds().reduced (20, 0).removeFromTop (44);
    g.setFont (Theme::font (28.0f));
    // Each letter of the name takes the next effect color.
    const juce::String name = "BROKEBOY";
    float x = (float) title.getX();
    for (int i = 0; i < name.length(); ++i)
    {
        const auto ch = name.substring (i, i + 1);
        g.setColour (Theme::slotColour[i % NumSlots]);
        juce::GlyphArrangement ga;
        ga.addLineOfText (g.getCurrentFont(), ch, 0.0f, 0.0f);
        const float w = ga.getBoundingBox (0, -1, true).getWidth() + 2.0f;
        g.drawText (ch, juce::Rectangle<float> (x, (float) title.getY(), w + 4.0f, (float) title.getHeight()),
                    juce::Justification::centredLeft);
        x += w;
    }
    g.setColour (Theme::dim);
    g.setFont (Theme::font (11.0f, false));
    g.drawText ("drag tiles to reorder   |   click the square to switch on/off", title, juce::Justification::centredRight);
}

void BrokeboyEditor::resized()
{
    auto r = getLocalBounds().reduced (20, 0);
    r.removeFromTop (44);
    auto row = r.removeFromTop (84);
    auto out = row.removeFromRight (84);
    row.removeFromRight (16);
    chain.setBounds (row);
    outLabel.setBounds (out.removeFromTop (16));
    outKnob.setBounds (out);
    r.removeFromTop (14);
    const auto panelBounds = r.withTrimmedBottom (16);
    for (auto& panel : panels) panel->setBounds (panelBounds);
}
