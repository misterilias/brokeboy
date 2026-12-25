// One-pole smoother: glides a value to its target so knob moves never click.
// Reaches 99% of the target after `timeSeconds`; never overshoots.
#pragma once
#include <algorithm>
#include <cmath>

struct Smoother
{
    void reset (double sampleRate, double timeSeconds, float initial)
    {
        const double samples = std::max (1.0, timeSeconds * sampleRate);
        coeff = (float) std::exp (-4.605170186 / samples); // ln(100)
        value = target = initial;
    }
    void setTarget (float t) { target = t; }
    void snap (float v) { value = target = v; }
    float next()
    {
        value = target + coeff * (value - target);
        if (std::abs (value - target) < 1.0e-7f) value = target;
        return value;
    }
    float current() const { return value; }
    bool isSmoothing() const { return value != target; }

private:
    float coeff = 0.0f, value = 0.0f, target = 0.0f;
};
