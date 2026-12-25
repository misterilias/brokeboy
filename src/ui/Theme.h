// Brokeboy's colors and fonts.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "dsp/ChainOrder.h"

namespace Theme
{
inline const juce::Colour background { 0xff0e0e12 };
inline const juce::Colour panel { 0xff17171d };
inline const juce::Colour track { 0xff2a2a33 };
inline const juce::Colour text { 0xffeeeef2 };
inline const juce::Colour dim { 0xff7a7a88 };

inline const juce::Colour slotColour[NumSlots] = {
    juce::Colour (0xff00e5ff), // Delay: cyan
    juce::Colour (0xffff7a1a), // Saturate: orange
    juce::Colour (0xffff2bd6), // Pitch: magenta
    juce::Colour (0xffb6ff00), // Crush: acid green
};
inline const char* const slotName[NumSlots] = { "DELAY", "SATURATE", "PITCH", "CRUSH" };
inline constexpr bool slotBuilt[NumSlots] = { true, false, false, false };

inline juce::Font font (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}
}
