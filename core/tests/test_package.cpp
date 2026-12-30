// Package loader and validator on test packages (ADR-001 §9 seam 3; hooks for V-12 b, c(ii)).
#include <filesystem>
#include <fstream>

#include "test_util.hpp"
#include "vss/package.hpp"
#include "vss/schema.hpp"
#include "vss_test.hpp"

using namespace vss;
namespace fs = std::filesystem;

static bool any_contains(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& e : v)
        if (e.find(s) != std::string::npos) return true;
    return false;
}
static void dump(const LoadResult& r) {
    for (const auto& e : r.errors) std::printf("    error: %s\n", e.c_str());
}

TEST("FX-PRESCRIBED loads in a test build; hash and geometry present") {
    Package p;
    const auto r = load_package(vss_test::pkg("prescribed"), p);
    dump(r);
    CHECK(r.ok);
    CHECK(p.hash.size() == 64);
    CHECK(p.geometry.cylinders == 6);
    CHECK(p.initial_states.size() == 2);
    std::printf("  FX-PRESCRIBED package hash %s\n", p.hash.c_str());
}

TEST("V-12 b: two components writing the same signal are refused, naming both (I1b: non-omega duplicate)") {
    // I1b (lead ruling): two speed sources are refused by the crank.speed_source count (fixture two_speed_sources),
    // so dup_writer now duplicates driver.accelerator / driver.ignition with two pedal components.
    Package p;
    const auto r = load_package(vss_test::pkg("dup_writer"), p);
    dump(r);
    CHECK(!r.ok);
    CHECK(any_contains(r.errors, "'driver.accelerator' has two writers") && any_contains(r.errors, "'driver.ignition' has two writers"));
    CHECK(any_contains(r.errors, "component pedals (") && any_contains(r.errors, "component pedals_b ("));
    // C2.10: engine.theta is written by core.crank only, so it is not reported as duplicated.
    CHECK(!any_contains(r.errors, "engine.theta"));
    CHECK(r.errors.size() == 2);
}

TEST("C2.10: core.crank is the engine.theta writer") {
    bool found = false;
    for (const auto& s : core_services())
        if (s.name == "core.crank") found = s.writes.size() == 1 && s.writes[0] == "engine.theta";
    CHECK(found);
}

TEST("missing parameter id is refused, naming type and id") {
    Package p;
    const auto r = load_package(vss_test::pkg("missing_param"), p);
    dump(r);
    CHECK(!r.ok);
    CHECK(any_contains(r.errors, "requires parameter 'rod_length'"));
    CHECK(any_contains(r.errors, "ice.prescribed_speed@0"));
}

TEST("schema violations are all reported") {
    Package p;
    const auto r = load_package(vss_test::pkg("bad_schema"), p);
    dump(r);
    CHECK(!r.ok);
    for (const char* s : {"/format_version", "/id", "/version", "/display_name", "/units", "/components/0/type",
                          "/initial_states", "/extra_field"})
        CHECK_MSG(any_contains(r.errors, s), "no error for %s", s);
}

TEST("unknown type or interface version is refused") {
    Package p;
    const auto r = load_package(vss_test::pkg("unknown_type"), p);
    dump(r);
    CHECK(!r.ok);
    CHECK(any_contains(r.errors, "unknown component type 'ice.turbine@1'"));
}

TEST("V-12 c(ii): @0 type from a package outside core/tests is refused") {
    // Copy FX-PRESCRIBED to the build tree (outside core/tests) with its parameter path made absolute.
    const fs::path dst = fs::path(VSS_BINARY_TESTS_DIR) / "outside_pkg";
    fs::remove_all(dst);
    fs::create_directories(dst / "states");
    fs::copy_file(vss_test::pkg("prescribed") + "/states/prescribed.json", dst / "states/prescribed.json");
    fs::copy_file(vss_test::pkg("prescribed") + "/states/prescribed_stopped.json", dst / "states/prescribed_stopped.json");
    std::ifstream in(vss_test::pkg("prescribed") + "/vehicle.json");
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const std::string from = "../../../../data/BNR34.engine.params.json";
    for (size_t pos; (pos = text.find(from)) != std::string::npos;) text.replace(pos, from.size(), VSS_DATA_PARAMS);
    std::ofstream(dst / "vehicle.json") << text;
    Package p;
    const auto r = load_package(dst.string(), p);
    dump(r);
    CHECK(!r.ok);
    CHECK(any_contains(r.errors, "test-only type 'ice.prescribed_speed@0' is refused"));
    CHECK(any_contains(r.errors, "is not under"));
}

TEST("validator rejects unsupported schema keywords instead of skipping them") {
    const auto e = validate_json(nlohmann::json::parse(R"({"type":"object","oneOf":[]})"), nlohmann::json::object());
    CHECK(any_contains(e, "'oneOf' is not supported"));
}

VSS_TEST_MAIN
