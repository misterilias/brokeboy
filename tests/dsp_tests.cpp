#include "../tests/TestKit.h"

TEST(skeletonRuns) { CHECK(1 + 1 == 2); }

int main() { return testkit::runAll(); }
