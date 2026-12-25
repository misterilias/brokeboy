#include "ChainStrip.h"
#include "../Params.h"

namespace { constexpr float gap = 26.0f; }

ChainStrip::ChainStrip (BrokeboyProcessor& p) : processor (p) { startTimerHz (15); }

juce::Rectangle<float> ChainStrip::tileBounds (int position) const
{
    const float w = ((float) getWidth() - gap * (NumSlots - 1)) / NumSlots;
    return { (float) position * (w + gap), 0.0f, w, (float) getHeight() };
}

juce::Rectangle<float> ChainStrip::powerBounds (juce::Rectangle<float> tile) const
{
    return { tile.getRight() - 30.0f, tile.getY() + 10.0f, 20.0f, 20.0f };
}

int ChainStrip::positionAt (float x) const
{
    const float step = tileBounds (1).getX();
    return juce::jlimit (0, NumSlots - 1, (int) std::floor (x / step));
}

bool ChainStrip::isOn (int slot) const
{
    return processor.apvts.getRawParameterValue (ParamIDs::slotOn[slot])->load() > 0.5f;
}

void ChainStrip::drawTile (juce::Graphics& g, int slot, juce::Rectangle<float> r)
{
    const auto colour = Theme::slotColour[slot];
    const bool on = isOn (slot);
    const float corner = 10.0f;

    g.setColour (on ? colour : Theme::panel);
    g.fillRoundedRectangle (r, corner);
    g.setColour (colour);
    g.drawRoundedRectangle (r.reduced (1.5f), corner, slot == selected ? 4.0f : 2.0f);
    if (slot == selected)
    {
        g.setColour (Theme::text);
        g.fillRoundedRectangle (r.getCentreX() - 18.0f, r.getBottom() - 9.0f, 36.0f, 4.0f, 2.0f);
    }

    const auto ink = on ? Theme::background : colour;
    g.setColour (ink);
    g.setFont (Theme::font (20.0f));
    g.drawText (Theme::slotName[slot], r.reduced (14.0f, 0.0f).withTrimmedTop (r.getHeight() * 0.35f),
                juce::Justification::topLeft);
    g.setFont (Theme::font (11.0f, false));
    g.drawText (! Theme::slotBuilt[slot] ? "SOON" : (on ? "ON" : "OFF"),
                r.reduced (14.0f, 12.0f), juce::Justification::topLeft);

    auto pb = powerBounds (r);
    g.setColour (ink);
    if (on) g.fillRoundedRectangle (pb.reduced (4.0f), 2.0f);
    g.drawRoundedRectangle (pb, 3.0f, 2.0f);
}

void ChainStrip::paint (juce::Graphics& g)
{
    const auto order = processor.getOrder();

    for (int i = 0; i < NumSlots - 1; ++i)
    {
        auto a = tileBounds (i), b = tileBounds (i + 1);
        const float y = a.getCentreY(), x0 = a.getRight() + 5.0f, x1 = b.getX() - 5.0f;
        juce::Path arrow;
        arrow.addArrow ({ x0, y, x1, y }, 3.0f, 10.0f, 8.0f);
        g.setColour (Theme::dim);
        g.fillPath (arrow);
    }

    for (int pos = 0; pos < NumSlots; ++pos)
    {
        const int slot = order.slots[(size_t) pos];
        if (dragging && pos == dragFrom)
        {
            g.setColour (Theme::track);
            g.drawRoundedRectangle (tileBounds (pos).reduced (2.0f), 10.0f, 1.5f);
            continue;
        }
        drawTile (g, slot, tileBounds (pos));
    }

    if (dragging)
    {
        auto r = tileBounds (dragFrom).withX (juce::jlimit (0.0f, (float) getWidth() - tileBounds (0).getWidth(), dragX - dragOffset));
        drawTile (g, order.slots[(size_t) dragFrom], r);
    }
}

void ChainStrip::mouseDown (const juce::MouseEvent& e)
{
    const int pos = positionAt (e.position.x);
    const auto tile = tileBounds (pos);
    if (! tile.contains (e.position)) return;
    const int slot = processor.getOrder().slots[(size_t) pos];

    if (powerBounds (tile).expanded (4.0f).contains (e.position))
    {
        if (auto* param = processor.apvts.getParameter (ParamIDs::slotOn[slot]))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (isOn (slot) ? 0.0f : 1.0f);
            param->endChangeGesture();
        }
        repaint();
        return;
    }

    selected = slot;
    if (onSelect) onSelect (slot);
    dragFrom = pos;
    dragOffset = e.position.x - tile.getX();
    repaint();
}

void ChainStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (dragFrom < 0) return;
    if (! dragging && e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    dragX = e.position.x;
    repaint();
}

void ChainStrip::mouseUp (const juce::MouseEvent& e)
{
    if (dragging)
    {
        const float centre = e.position.x - dragOffset + tileBounds (0).getWidth() * 0.5f;
        auto order = processor.getOrder();
        order.move (dragFrom, positionAt (centre));
        processor.setOrder (order);
    }
    dragging = false;
    dragFrom = -1;
    repaint();
}
