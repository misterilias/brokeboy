#include "TapeDelay.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double twoPi = 6.283185307179586;
constexpr float maxFeedback = 0.98f;   // always decays eventually
constexpr float safetyLimit = 3.0f;

float onePoleCoeff (float hz, double sr)
{
    hz = std::clamp (hz, 5.0f, (float) (sr * 0.45));
    return 1.0f - (float) std::exp (-twoPi * hz / sr);
}
}

void TapeDelay::prepare (double sampleRate, int, int)
{
    sr = sampleRate;
    size = (int) std::ceil (maxSeconds * sr) + 8;
    for (auto& l : lines) l.buf.assign ((size_t) size, 0.0f);
    envAttack = 1.0f - (float) std::exp (-1.0 / (0.010 * sr));
    envRelease = 1.0f - (float) std::exp (-1.0 / (0.250 * sr));
    delaySmooth.reset (sr, 0.15, 0.0f);
    for (auto* s : { &feedback, &dirt, &mix, &wobble, &lowCut, &highCut, &duck, &pingPong })
        s->reset (sr, 0.03, 0.0f);
    firstParams = true;
    reset();
}

void TapeDelay::reset()
{
    for (auto& l : lines)
    {
        std::fill (l.buf.begin(), l.buf.end(), 0.0f);
        l.hp = l.lp1 = l.lp2 = {};
        l.lastOut = 0.0f;
    }
    writePos = 0;
    lfoSlow = lfoFast = 0.0;
    env = 0.0f;
}

void TapeDelay::setParams (const TapeDelayParams& p)
{
    target = p;
    const float delaySamples = (float) std::clamp (p.timeSeconds * sr, 1.0, maxSeconds * sr);
    const float values[] = { delaySamples, std::clamp (p.feedback, 0.0f, 1.0f), std::clamp (p.dirt, 0.0f, 1.0f),
                             std::clamp (p.mix, 0.0f, 1.0f), std::clamp (p.wobble, 0.0f, 1.0f), p.lowCutHz,
                             p.highCutHz, std::clamp (p.duck, 0.0f, 1.0f), p.pingPong ? 1.0f : 0.0f };
    Smoother* smoothers[] = { &delaySmooth, &feedback, &dirt, &mix, &wobble, &lowCut, &highCut, &duck, &pingPong };
    for (int i = 0; i < 9; ++i)
    {
        if (firstParams) smoothers[i]->snap (values[i]);
        else smoothers[i]->setTarget (values[i]);
    }
    firstParams = false;
}

float TapeDelay::readHermite (const Line& l, float delaySamples) const
{
    float readPos = (float) writePos - delaySamples;
    while (readPos < 0.0f) readPos += (float) size;
    const int i1 = (int) readPos;
    const float t = readPos - (float) i1;
    auto at = [&] (int i) { return l.buf[(size_t) ((i % size + size) % size)]; };
    const float y0 = at (i1 - 1), y1 = at (i1), y2 = at (i1 + 1), y3 = at (i1 + 2);
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}

// What gets written to tape: low cut, 2-pole high cut (darker with dirt), soft clip.
float TapeDelay::loopProcess (Line& l, float x, float hpA, float lpA, float dirtAmt) const
{
    x -= l.hp.lp (x, hpA);
    x = l.lp2.lp (l.lp1.lp (x, lpA), lpA);
    // Unity gain for quiet signals, clips at `ceiling` when loud. The x*x term adds
    // even (warm) harmonics; the low cut removes the DC it creates.
    const float ceiling = 1.5f - 1.2f * dirtAmt;
    const float shaped = x + 0.15f * dirtAmt * x * std::abs (x);
    return ceiling * std::tanh (shaped / ceiling);
}

void TapeDelay::process (float* const* channels, int numChannels, int numSamples)
{
    numChannels = std::clamp (numChannels, 1, 2);
    const bool stereo = numChannels == 2;

    for (int n = 0; n < numSamples; ++n)
    {
        const float baseDelay = delaySmooth.next();
        const float fb = std::min (feedback.next(), 1.0f) * maxFeedback;
        const float dirtAmt = dirt.next();
        const float wet = mix.next();
        const float wob = wobble.next();
        const float hpA = onePoleCoeff (lowCut.next(), sr);
        const float lpA = onePoleCoeff (highCut.next() * (1.0f - 0.65f * dirtAmt), sr);
        const float duckAmt = duck.next();
        const float pp = stereo ? pingPong.next() : 0.0f;

        // Wobble: slow drift plus faster flutter, up to 2.5 ms.
        const float depth = (float) (0.0025 * sr) * wob;
        const float mod = depth * (0.5f + 0.375f * (float) std::sin (lfoSlow) + 0.125f * (float) std::sin (lfoFast));
        lfoSlow += twoPi * 0.4 / sr; if (lfoSlow > twoPi) lfoSlow -= twoPi;
        lfoFast += twoPi * 5.5 / sr; if (lfoFast > twoPi) lfoFast -= twoPi;
        const float d = std::clamp (baseDelay + mod, 2.0f, (float) size - 4.0f);

        const float dryL = channels[0][n];
        const float dryR = stereo ? channels[1][n] : dryL;
        env += (std::max (std::abs (dryL), std::abs (dryR)) > env ? envAttack : envRelease)
               * (std::max (std::abs (dryL), std::abs (dryR)) - env);
        const float duckGain = 1.0f - duckAmt * std::min (1.0f, env * 4.0f);

        const float outL = readHermite (lines[0], d);
        const float outR = stereo ? readHermite (lines[1], d) : 0.0f;

        // Normal: each side feeds itself. Ping-pong: mono input enters left, repeats cross over.
        const float mono = 0.5f * (dryL + dryR);
        const float inL = (1.0f - pp) * dryL + pp * mono;
        const float inR = (1.0f - pp) * dryR;
        const float fbL = (1.0f - pp) * outL + pp * outR;
        const float fbR = (1.0f - pp) * outR + pp * outL;

        float wL = loopProcess (lines[0], inL + fb * fbL, hpA, lpA, dirtAmt);
        float wR = stereo ? loopProcess (lines[1], inR + fb * fbR, hpA, lpA, dirtAmt) : 0.0f;
        if (! std::isfinite (wL) || ! std::isfinite (wR)) { reset(); wL = wR = 0.0f; }
        lines[0].buf[(size_t) writePos] = std::clamp (wL, -safetyLimit, safetyLimit);
        if (stereo) lines[1].buf[(size_t) writePos] = std::clamp (wR, -safetyLimit, safetyLimit);
        writePos = (writePos + 1) % size;

        // Dry stays at full level up to 50% mix, echoes reach full level at 50%.
        const float dryGain = std::min (1.0f, 2.0f * (1.0f - wet));
        const float wetGain = std::min (1.0f, 2.0f * wet) * duckGain;
        channels[0][n] = dryL * dryGain + outL * wetGain;
        if (stereo) channels[1][n] = dryR * dryGain + outR * wetGain;
    }
}
