#include "TestKit.h"
#include "DelayTime.h"
#include "Smoother.h"
#include <cmath>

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

int main() { return testkit::runAll(); }
