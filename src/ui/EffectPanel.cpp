#include "EffectPanel.h"

EffectPanel::EffectPanel (BrokeboyProcessor& p, int s, std::vector<Control> main, std::vector<Control> advanced)
    : processor (p), slot (s), colour (Theme::slotColour[s])
{
    for (auto& c : main) mainWidgets.push_back (makeWidget (c, true));
    for (auto& c : advanced) advancedWidgets.push_back (makeWidget (c, false));

    advancedButton.setColour (juce::ToggleButton::tickColourId, colour);
    advancedButton.setClickingTogglesState (true);
    advancedButton.onClick = [this] { setAdvancedVisible (advancedButton.getToggleState());
                                      if (onAdvancedChanged) onAdvancedChanged (advancedButton.getToggleState()); };
    addChildComponent (advancedButton);
    advancedButton.setVisible (! advancedWidgets.empty());
    setAdvancedVisible (false);
    updateSwaps();
    startTimerHz (10);
}

std::unique_ptr<EffectPanel::Widget> EffectPanel::makeWidget (const Control& c, bool big)
{
    auto w = std::make_unique<Widget>();
    w->spec = c;
    w->label.setText (c.label, juce::dontSendNotification);
    w->label.setJustificationType (juce::Justification::centred);
    w->label.setFont (Theme::font (big ? 15.0f : 11.0f));
    w->label.setColour (juce::Label::textColourId, big ? Theme::text : Theme::dim);
    addAndMakeVisible (w->label);

    auto makeSlider = [&] (const char* id, std::unique_ptr<juce::Slider>& slider,
                           std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att)
    {
        slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, big ? 20 : 16);
        slider->setColour (juce::Slider::rotarySliderFillColourId, colour);
        slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider->setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        addAndMakeVisible (*slider);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, *slider);
    };

    if (c.isSwitch)
    {
        w->toggle = std::make_unique<juce::ToggleButton> ("ON");
        w->toggle->setColour (juce::ToggleButton::tickColourId, colour);
        addAndMakeVisible (*w->toggle);
        w->toggleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, c.paramId, *w->toggle);
    }
    else
    {
        makeSlider (c.paramId, w->slider, w->sliderAtt);
        if (c.altParamId != nullptr) makeSlider (c.altParamId, w->altSlider, w->altAtt);
    }
    return w;
}

void EffectPanel::updateSwaps()
{
    for (auto* list : { &mainWidgets, &advancedWidgets })
        for (auto& w : *list)
            if (w->altSlider != nullptr && w->spec.switchParamId != nullptr)
            {
                const bool alt = processor.apvts.getRawParameterValue (w->spec.switchParamId)->load() > 0.5f;
                const bool rowVisible = list == &mainWidgets || isAdvancedVisible();
                w->slider->setVisible (rowVisible && ! alt);
                w->altSlider->setVisible (rowVisible && alt);
            }
}

void EffectPanel::timerCallback() { updateSwaps(); }

void EffectPanel::setAdvancedVisible (bool shown)
{
    advancedButton.setToggleState (shown, juce::dontSendNotification);
    for (auto& w : advancedWidgets)
    {
        w->label.setVisible (shown);
        if (w->slider) w->slider->setVisible (shown);
        if (w->toggle) w->toggle->setVisible (shown);
    }
    updateSwaps();
    repaint();
}

void EffectPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (r, 14.0f);
    g.setColour (colour);
    g.fillRoundedRectangle (r.removeFromLeft (6.0f).reduced (0.0f, 14.0f), 3.0f);

    g.setFont (Theme::font (26.0f));
    g.drawText (Theme::slotName[slot], getLocalBounds().reduced (24, 12).removeFromTop (34), juce::Justification::centredLeft);

    if (! Theme::slotBuilt[slot])
    {
        const auto centre = getLocalBounds().getCentre();
        g.setFont (Theme::font (40.0f));
        g.drawText ("COMING SOON", juce::Rectangle<int> (0, centre.y - 40, getWidth(), 50), juce::Justification::centred);
        g.setColour (Theme::dim);
        g.setFont (Theme::font (14.0f, false));
        g.drawText ("This effect passes your sound through untouched for now.",
                    juce::Rectangle<int> (0, centre.y + 16, getWidth(), 24), juce::Justification::centred);
    }

    if (isAdvancedVisible() && ! advancedWidgets.empty())
    {
        g.setColour (Theme::background.withAlpha (0.6f));
        g.fillRoundedRectangle (advancedArea.toFloat(), 10.0f);
    }
}

void EffectPanel::layoutRow (std::vector<std::unique_ptr<Widget>>& row, juce::Rectangle<int> area, int knobSize)
{
    if (row.empty()) return;
    const int cell = area.getWidth() / (int) row.size();
    for (auto& w : row)
    {
        auto c = area.removeFromLeft (cell);
        w->label.setBounds (c.removeFromTop (knobSize > 80 ? 22 : 16));
        if (w->toggle) w->toggle->setBounds (c.withSizeKeepingCentre (60, 26).withY (c.getY() + 8));
        auto k = c.withSizeKeepingCentre (knobSize + 20, c.getHeight());
        if (w->slider) w->slider->setBounds (k);
        if (w->altSlider) w->altSlider->setBounds (k);
    }
}

void EffectPanel::resized()
{
    auto r = getLocalBounds().reduced (24, 12);
    auto top = r.removeFromTop (34);
    advancedButton.setBounds (top.removeFromRight (110).withSizeKeepingCentre (110, 28));

    advancedArea = r.removeFromBottom (100).expanded (8, 0);
    r.removeFromBottom (6);
    layoutRow (mainWidgets, r.reduced (10, 0), 110);
    layoutRow (advancedWidgets, advancedArea.reduced (8, 6), 48);
}
