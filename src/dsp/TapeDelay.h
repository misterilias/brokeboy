// Brokeboy's tape-style echo. Every repeat passes through filters and a soft
// saturator inside the loop, so each echo is darker and dirtier than the last.
#pragma once
#include "Smoother.h"
#include <vector>

struct TapeDelayParams
{
    double timeSeconds = 0.375;
    float feedback = 0.45f;  // 0..1
    float dirt = 0.35f;      // 0..1
    float mix = 0.3f;        // 0..1
    float wobble = 0.15f;    // 0..1
    float lowCutHz = 120.0f;
    float highCutHz = 6000.0f;
    float duck = 0.0f;       // 0..1
    bool pingPong = false;
};

class TapeDelay
{
public:
    static constexpr double maxSeconds = 4.0;

    void prepare (double sampleRate, int maxBlock, int numChannels);
    void reset();
    void setParams (const TapeDelayParams&);
    // In place. numChannels is 1 or 2.
    void process (float* const* channels, int numChannels, int numSamples);

private:
    struct OnePole { float z = 0.0f; float lp (float x, float a) { z += a * (x - z); return z; } };
    struct Line
    {
        std::vector<float> buf;
        OnePole hp, lp1, lp2;
        float lastOut = 0.0f;
    };

    float readHermite (const Line&, float delaySamples) const;
    float loopProcess (Line&, float x, float hpA, float lpA, float dirt) const;

    double sr = 48000.0;
    int size = 0, writePos = 0;
    Line lines[2];
    TapeDelayParams target;
    bool firstParams = true;
    Smoother delaySmooth, feedback, dirt, mix, wobble, lowCut, highCut, duck, pingPong;
    double lfoSlow = 0.0, lfoFast = 0.0;
    float env = 0.0f, envAttack = 0.0f, envRelease = 0.0f;
};
