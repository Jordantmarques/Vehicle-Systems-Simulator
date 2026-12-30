// Minimal test harness (no external dependency). Each test executable is one ctest test.
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace vss_test {

struct Case {
    const char* name;
    std::function<void()> fn;
};
inline std::vector<Case>& registry() {
    static std::vector<Case> r;
    return r;
}
inline int& failures() {
    static int f = 0;
    return f;
}
struct Reg {
    Reg(const char* n, std::function<void()> f) { registry().push_back({n, std::move(f)}); }
};

inline int run_all(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int run = 0;
    for (auto& c : registry()) {
        if (filter && std::string(c.name).find(filter) == std::string::npos) continue;
        const int before = failures();
        try {
            c.fn();
        } catch (const std::exception& e) {
            std::printf("  EXCEPTION in %s: %s\n", c.name, e.what());
            ++failures();
        }
        std::printf("[%s] %s\n", failures() == before ? "PASS" : "FAIL", c.name);
        ++run;
    }
    std::printf("%d test(s), %d failed check(s)\n", run, failures());
    return failures() == 0 && run > 0 ? 0 : 1;
}

}  // namespace vss_test

#define VSS_CAT2(a, b) a##b
#define VSS_CAT(a, b) VSS_CAT2(a, b)
#define TEST(name)                                                              \
    static void VSS_CAT(test_fn_, __LINE__)();                                  \
    static vss_test::Reg VSS_CAT(test_reg_, __LINE__)(name, VSS_CAT(test_fn_, __LINE__)); \
    static void VSS_CAT(test_fn_, __LINE__)()

#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::printf("  CHECK failed %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
            ++vss_test::failures();                                                       \
        }                                                                                 \
    } while (0)

#define CHECK_MSG(cond, ...)                                                              \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::printf("  CHECK failed %s:%d: %s -- ", __FILE__, __LINE__, #cond);       \
            std::printf(__VA_ARGS__);                                                     \
            std::printf("\n");                                                            \
            ++vss_test::failures();                                                       \
        }                                                                                 \
    } while (0)

#define CHECK_NEAR(a, b, tol)                                                             \
    do {                                                                                  \
        const double va_ = (a), vb_ = (b);                                                \
        if (!(std::fabs(va_ - vb_) <= (tol))) {                                           \
            std::printf("  CHECK_NEAR failed %s:%d: %s = %.17g, %s = %.17g, |diff| = %.3g > %.3g\n", \
                        __FILE__, __LINE__, #a, va_, #b, vb_, std::fabs(va_ - vb_), (double)(tol)); \
            ++vss_test::failures();                                                       \
        }                                                                                 \
    } while (0)

#define VSS_TEST_MAIN \
    int main(int argc, char** argv) { return vss_test::run_all(argc, argv); }
