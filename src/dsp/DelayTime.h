// Note divisions for the tempo-synced delay. Order = the choice parameter's index:
// never reorder (saved FL projects store the index).
#pragma once
#include <array>
#include <cmath>

enum class Division { d1_32, d1_16T, d1_16, d1_16D, d1_8T, d1_8, d1_8D, d1_4T, d1_4, d1_4D, d1_2, d1_1 };

inline constexpr std::array<const char*, 12> divisionNames {
    "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2", "1/1"
};

// Length of the division in beats (quarter notes).
inline double divisionBeats (Division d)
{
    switch (d)
    {
        case Division::d1_32:  return 0.125;
        case Division::d1_16T: return 0.25 * 2.0 / 3.0;
        case Division::d1_16:  return 0.25;
        case Division::d1_16D: return 0.375;
        case Division::d1_8T:  return 0.5 * 2.0 / 3.0;
        case Division::d1_8:   return 0.5;
        case Division::d1_8D:  return 0.75;
        case Division::d1_4T:  return 2.0 / 3.0;
        case Division::d1_4:   return 1.0;
        case Division::d1_4D:  return 1.5;
        case Division::d1_2:   return 2.0;
        case Division::d1_1:   return 4.0;
    }
    return 1.0;
}

// Seconds for a division at a tempo. No/invalid tempo counts as 120 BPM.
inline double divisionSeconds (Division d, double bpm)
{
    if (! std::isfinite (bpm) || bpm <= 0.0) bpm = 120.0;
    return divisionBeats (d) * 60.0 / bpm;
}
