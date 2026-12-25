#include "TestKit.h"
#include "DelayTime.h"
#include "Smoother.h"
#include "TapeDelay.h"
#include "ChainOrder.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

static bool near (double a, double b, double tol = 1e-4) { return std::abs (a - b) <= tol; }

TEST(divisionMath)
{
    CHECK(near (divisionSeconds (Division::d1_8D, 120.0), 0.375));
    CHECK(near (divisionSeconds (Division::d1_4T, 120.0), 1.0 / 3.0));
    CHECK(near (divisionSeconds (Division::d1_1, 120.0), 2.0));
    CHECK(near (divisionSeconds (Division::d1_4, 0.0), 0.5));
    CHECK(near (divisionSeconds (Division::d1_4, NAN), 0.5));
}

TEST(smootherReachesTargetWithoutOvershoot)
{
    Smoother s;
    s.reset (48000.0, 0.1, 0.0f);
    s.setTarget (1.0f);
    float v = 0.0f, maxV = 0.0f;
    for (int i = 0; i < 4800; ++i) { v = s.next(); maxV = std::max (maxV, v); }
    CHECK(v >= 0.99f);
    CHECK(maxV <= 1.0f);
}

// ---- TapeDelay -------------------------------------------------------------
using Stereo = std::vector<std::vector<float>>;

static TapeDelayParams cleanParams()
{
    TapeDelayParams p;
    p.timeSeconds = 0.1; p.feedback = 0.5f; p.dirt = 0.0f; p.mix = 1.0f; p.wobble = 0.0f;
    p.lowCutHz = 20.0f; p.highCutHz = 20000.0f; p.duck = 0.0f; p.pingPong = false;
    return p;
}

// Runs `in` through a delay in blocks of `block` samples. `change` may alter params mid-way.
static Stereo run (const Stereo& in, TapeDelayParams p, int block = 512,
                   std::function<void (int, TapeDelayParams&)> change = {})
{
    TapeDelay d;
    const int ch = (int) in.size(), n = (int) in[0].size();
    d.prepare (48000.0, block, ch);
    d.setParams (p);
    Stereo out = in;
    for (int pos = 0; pos < n; pos += block)
    {
        if (change) { change (pos, p); d.setParams (p); }
        const int len = std::min (block, n - pos);
        float* ptrs[2] = { out[0].data() + pos, ch > 1 ? out[1].data() + pos : nullptr };
        d.process (ptrs, ch, len);
    }
    return out;
}

static Stereo silence (int n, int ch = 2) { return Stereo (ch, std::vector<float> (n, 0.0f)); }
static Stereo noise (int n, float amp, int ch = 2)
{
    std::mt19937 rng (7); std::uniform_real_distribution<float> u (-amp, amp);
    Stereo s = silence (n, ch);
    for (auto& c : s) for (auto& x : c) x = u (rng);
    return s;
}
static double energy (const std::vector<float>& x, int a, int b)
{ double e = 0; for (int i = a; i < b; ++i) e += (double) x[i] * x[i]; return e; }
static double hfRatio (const std::vector<float>& x, int a, int b)
{ double d = 0; for (int i = a + 1; i < b; ++i) d += std::pow (x[i] - x[i - 1], 2.0); return d / energy (x, a, b); }
static float maxStep (const std::vector<float>& x)
{ float m = 0; for (size_t i = 1; i < x.size(); ++i) m = std::max (m, std::abs (x[i] - x[i - 1])); return m; }
static bool allFinite (const Stereo& s)
{ for (auto& c : s) for (float x : c) if (! std::isfinite (x)) return false; return true; }

TEST(firstEchoAt4800)
{
    auto in = silence (20000); in[0][0] = in[1][0] = 1.0f;
    auto out = run (in, cleanParams());
    int peak = 1;
    for (int i = 1; i < 9000; ++i) if (std::abs (out[0][i]) > std::abs (out[0][peak])) peak = i;
    CHECK(std::abs (peak - 4800) <= 2);
}

TEST(echoesDecay)
{
    auto in = silence (20000); in[0][0] = in[1][0] = 1.0f;
    auto out = run (in, cleanParams());
    auto peakIn = [&] (int a, int b) { float m = 0; for (int i = a; i < b; ++i) m = std::max (m, std::abs (out[0][i])); return m; };
    CHECK(peakIn (9400, 10200) < peakIn (4600, 5400));
    CHECK(peakIn (9400, 10200) > 0.0f);
}

TEST(echoesGetDarker)
{
    auto in = silence (24000);
    auto burst = noise (1000, 0.5f);
    for (int c = 0; c < 2; ++c) std::copy (burst[c].begin(), burst[c].end(), in[c].begin());
    auto p = cleanParams(); p.feedback = 0.8f; p.dirt = 0.5f; p.highCutHz = 6000.0f;
    auto out = run (in, p);
    double first = hfRatio (out[0], 4800, 5800), third = hfRatio (out[0], 14400, 15400);
    CHECK(third < first * 0.8);
}

TEST(mixZeroIsDry)
{
    auto in = noise (10000, 0.5f);
    auto p = cleanParams(); p.mix = 0.0f;
    CHECK(run (in, p) == in);
}

TEST(lowMixKeepsDryFull)
{
    auto in = noise (4000, 0.5f);
    auto p = cleanParams(); p.mix = 0.3f;
    auto out = run (in, p);
    bool same = true;
    for (int i = 0; i < 4000; ++i) if (std::abs (out[0][i] - in[0][i]) > 1e-6f) same = false; // before first echo
    CHECK(same);
}

TEST(silenceStaysSilent)
{
    auto p = cleanParams(); p.dirt = 1.0f; p.wobble = 1.0f; p.feedback = 1.0f;
    auto out = run (silence (48000), p);
    CHECK(allFinite (out));
    bool zero = true; for (auto& c : out) for (float x : c) if (x != 0.0f) zero = false;
    CHECK(zero);
}

TEST(maxFeedbackStaysBounded)
{
    auto p = cleanParams(); p.feedback = 1.0f; p.dirt = 1.0f; p.wobble = 1.0f; p.lowCutHz = 20.0f; p.highCutHz = 20000.0f;
    auto out = run (noise (48000 * 30, 1.0f), p);
    CHECK(allFinite (out));
    float peak = 0; for (auto& c : out) for (float x : c) peak = std::max (peak, std::abs (x));
    CHECK(peak < 4.0f);
}

TEST(tempoChangeGlides)
{
    auto in = silence (96000);
    for (int i = 0; i < 96000; ++i) in[0][i] = in[1][i] = 0.5f * (float) std::sin (2.0 * 3.14159265358979 * 220.0 * i / 48000.0);
    auto p = cleanParams(); p.timeSeconds = 0.25; p.mix = 0.5f; p.feedback = 0.4f; p.highCutHz = 8000.0f;
    auto out = run (in, p, 512, [] (int pos, TapeDelayParams& q) { if (pos >= 48000) q.timeSeconds = 0.5; });
    CHECK(maxStep (out[0]) < 0.2f);
}

TEST(blockSizeIndependent)
{
    auto in = noise (20000, 0.5f);
    auto p = cleanParams(); p.dirt = 0.6f; p.wobble = 0.7f; p.duck = 0.5f; p.pingPong = true;
    auto a = run (in, p, 1), b = run (in, p, 4096);
    float worst = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < 20000; ++i) worst = std::max (worst, std::abs (a[c][i] - b[c][i]));
    CHECK(worst < 1e-5f);
}

TEST(duckLowersWet)
{
    auto in = silence (96000);
    for (int i = 0; i < 96000; ++i) in[0][i] = in[1][i] = 0.5f * (float) std::sin (2.0 * 3.14159265358979 * 110.0 * i / 48000.0);
    auto p = cleanParams();
    auto open = run (in, p);
    p.duck = 1.0f;
    auto ducked = run (in, p);
    CHECK(energy (ducked[0], 48000, 96000) < energy (open[0], 48000, 96000) * 0.25); // > 6 dB
}

TEST(pingPongAlternates)
{
    auto in = silence (20000); in[0][0] = in[1][0] = 1.0f;
    auto p = cleanParams(); p.pingPong = true;
    auto out = run (in, p);
    CHECK(energy (out[0], 4600, 5400) > 10 * energy (out[1], 4600, 5400));
    CHECK(energy (out[1], 9400, 10200) > 10 * energy (out[0], 9400, 10200));
}

TEST(monoWorks)
{
    auto in = silence (20000, 1); in[0][0] = 1.0f;
    auto p = cleanParams(); p.pingPong = true;
    auto out = run (in, p);
    CHECK(allFinite (out));
    CHECK(energy (out[0], 4600, 5400) > 0.1);
}

// ---- ChainOrder ------------------------------------------------------------
TEST(chainOrderMoveAndParse)
{
    ChainOrder o;
    CHECK(o.toString() == "0,1,2,3");
    o.move (0, 3);
    CHECK(o.toString() == "1,2,3,0");
    o.move (3, 1);
    CHECK(o.toString() == "1,0,2,3");
    CHECK(ChainOrder::parse ("3,2,1,0").toString() == "3,2,1,0");
    CHECK(ChainOrder::parse ("9,x").toString() == "0,1,2,3");
    CHECK(ChainOrder::parse ("0,0,1,2").toString() == "0,1,2,3");
    CHECK(ChainOrder::unpack (ChainOrder::parse ("2,3,0,1").pack()).toString() == "2,3,0,1");
    CHECK(ChainOrder::unpack (0xFFFFFFFFu).toString() == "0,1,2,3");
}

int main() { return testkit::runAll(); }
