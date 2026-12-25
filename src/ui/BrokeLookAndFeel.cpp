#include "BrokeLookAndFeel.h"

BrokeLookAndFeel::BrokeLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, Theme::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Theme::text);
}

void BrokeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float size = std::min (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (size, size);
    const float thickness = std::max (4.0f, size * 0.11f);
    const float radius = size * 0.5f - thickness * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path trackArc, valueArc;
    trackArc.addCentredArc (c.x, c.y, radius, radius, 0.0f, startAngle, endAngle, true);
    valueArc.addCentredArc (c.x, c.y, radius, radius, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (Theme::track);
    g.strokePath (trackArc, stroke);
    g.setColour (accent.withAlpha (s.isEnabled() ? 1.0f : 0.35f));
    g.strokePath (valueArc, stroke);

    const float inner = radius - thickness * 1.1f;
    g.setColour (Theme::panel.brighter (0.15f));
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2.0f, inner * 2.0f);
    const auto tip = c.getPointOnCircumference (inner * 0.85f, angle);
    const auto base = c.getPointOnCircumference (inner * 0.25f, angle);
    g.setColour (Theme::text);
    g.drawLine ({ base, tip }, std::max (2.0f, thickness * 0.45f));
}

void BrokeLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto accent = b.findColour (juce::ToggleButton::tickColourId);
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent : Theme::track.brighter (highlighted ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? Theme::background : Theme::text);
    g.setFont (Theme::font (12.0f));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

juce::Label* BrokeLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (Theme::font (13.0f));
    l->setColour (juce::Label::textColourId, Theme::text);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    return l;
}
