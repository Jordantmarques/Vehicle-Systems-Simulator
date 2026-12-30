// V-12 c(i) hook: linked against vss_core_notest (VSS_TEST_COMPONENTS=OFF, the shipped configuration).
#include "test_util.hpp"
#include "vss/package.hpp"
#include "vss/sim.hpp"
#include "vss_test.hpp"

using namespace vss;

TEST("V-12 c(i): @0 type refused in a VSS_TEST_COMPONENTS=OFF build, even from core/tests") {
    CHECK(!test_components_enabled());
    Package p;
    const auto r = load_package(vss_test::pkg("prescribed"), p);
    for (const auto& e : r.errors) std::printf("    error: %s\n", e.c_str());
    CHECK(!r.ok);
    bool found = false;
    for (const auto& e : r.errors) found = found || e.find("VSS_TEST_COMPONENTS=OFF") != std::string::npos;
    CHECK(found);
}

TEST("shipped build refuses the n_sub override") {
    Sim sim;
    CHECK(!sim.set_n_sub(4));
    CHECK(sim.n_sub() == kDefaultNSub);
}

VSS_TEST_MAIN
