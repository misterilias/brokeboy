// Tiny test helper: CHECK(cond) records failures; TEST(name) registers a test.
#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace testkit {
struct Test { const char* name; std::function<void()> fn; };
inline std::vector<Test>& all() { static std::vector<Test> t; return t; }
inline int& failures() { static int f = 0; return f; }
struct Reg { Reg(const char* n, std::function<void()> f) { all().push_back({n, std::move(f)}); } };
inline int runAll() {
    int failedTests = 0;
    for (auto& t : all()) {
        int before = failures();
        t.fn();
        bool ok = failures() == before;
        if (!ok) ++failedTests;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", t.name);
    }
    std::printf("%zu tests, %d failed\n", all().size(), failedTests);
    return failedTests == 0 ? 0 : 1;
}
}

#define TK_CAT2(a, b) a##b
#define TK_CAT(a, b) TK_CAT2(a, b)
#define TEST(name) static void name(); static testkit::Reg TK_CAT(reg_, name)(#name, name); static void name()
#define CHECK(cond) do { if (!(cond)) { ++testkit::failures(); \
    std::printf("  check failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__); } } while (0)
