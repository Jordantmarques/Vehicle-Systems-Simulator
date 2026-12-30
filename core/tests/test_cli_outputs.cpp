// Checks the files written by the CLI smoke tests (R6 L5, M3). Runs after the cli_* fixtures in ctest.
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss_test.hpp"

namespace fs = std::filesystem;
using nlohmann::json;

static const fs::path kOut = fs::path(VSS_BINARY_TESTS_DIR) / "cli_out";

static std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
static std::vector<std::string> lines(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::vector<std::string> v;
    for (std::string l; std::getline(in, l);)
        if (!l.empty()) v.push_back(l);
    return v;
}
static std::vector<json> jsonl(const fs::path& p) {
    std::vector<json> v;
    for (const auto& l : lines(p)) v.push_back(json::parse(l));
    return v;
}
static double deg(const json& a) { return a.at("deg").get<double>(); }

TEST("cli_run_step_cycle outputs: ops results, theta* rules, trace and event counts") {
    const auto dir = kOut / "step";
    const auto ops = jsonl(dir / "ops.jsonl");
    const auto run = json::parse(slurp(dir / "run.json"));
    CHECK(ops.size() == 12);
    if (ops.size() != 12) return;
    CHECK(ops[0]["op"] == "advance_to" && ops[0]["tick"] == 250);
    CHECK(ops[2]["op"] == "reads" && ops[2]["unchanged"] == true);
    const auto& st = ops[3]["result"];
    CHECK(ops[3]["op"] == "step_angle" && ops[3]["call"] == 71);
    CHECK(st["status"] == "ok" && st["n"] == 72 && st["delta_deg"] == 10.0);
    CHECK(std::fabs(deg(st["theta_star"]) - deg(st["theta_star_base"]) - 720.0) < 1e-9);
    CHECK(deg(st["theta_core"]) >= deg(st["theta_star"]));
    CHECK(ops[4]["at"] == "theta_star" && ops[4]["kinematics"]["cylinders"].size() == 6);
    CHECK(std::fabs(deg(ops[4]["kinematics"]["theta"]) - deg(st["theta_star"])) < 1e-9);
    CHECK(ops[6]["op"] == "frames" && std::llabs(ops[6]["ticks_run"].get<long long>() - 200) <= 1);
    const auto& au = ops[7]["result"];
    CHECK(au["status"] == "ok" && deg(au["theta_core"]) >= deg(ops[7]["target"]));
    // C2.9a: advance_until_angle while paused sets theta* := target, base := theta*, n := 0, delta kept.
    const auto& ap = ops[9]["result"];
    CHECK(ap["status"] == "ok");
    CHECK(deg(ap["theta_star"]) == deg(ops[9]["target"]));
    CHECK(deg(ap["theta_star_base"]) == deg(ap["theta_star"]) && ap["n"] == 0 && ap["delta_deg"] == 10.0);
    // C2.9: advance(n) while paused sets theta* := core theta.
    CHECK(ops[10]["op"] == "advance" && deg(ops[10]["paused"]["theta_star"]) == deg(ops[10]["paused"]["theta_core"]));
    const long long ticks = run["ticks_completed"].get<long long>();
    CHECK(ops[11]["snapshot"]["tick"] == ticks);
    CHECK((long long)lines(dir / "trace.csv").size() == ticks + 1);
    CHECK(lines(dir / "events.jsonl").size() == run["events_logged"].get<size_t>());
    CHECK(run["hash_layout"] == 1 && run["final_hash"] == ops[11]["hash"]);
}

TEST("M3: replay --out reproduces the run's hashes.csv, trace.csv and events.jsonl byte for byte") {
    const auto run = kOut / "tap";
    for (const char* d : {"replay_headless", "replay_60fps", "replay_jitter_r01", "replay_uncapped", "replay_144fps"}) {
        const auto rd = kOut / d;
        CHECK_MSG(fs::exists(rd / "replay.json"), "%s missing", d);
        if (!fs::exists(rd / "replay.json")) continue;
        const auto rj = json::parse(slurp(rd / "replay.json"));
        // The recording holds H every 100 ticks (ADR default); per-tick H is compared through hashes.csv below.
        CHECK_MSG(rj["mismatches"] == 0 && rj["hashes_checked"] == 100 && rj["hashes_recorded"] == 100 && rj["ticks"] == 10000, "%s", d);
        for (const char* f : {"hashes.csv", "trace.csv", "events.jsonl"})
            CHECK_MSG(slurp(run / f) == slurp(rd / f) && !slurp(rd / f).empty(), "%s/%s differs from the run", d, f);
    }
    const auto rj = json::parse(slurp(kOut / "replay_jitter_r01" / "replay.json"));
    CHECK(rj["driver"]["mode"] == "timecontrol" && rj["driver"]["rate"] == 0.1);
    CHECK(lines(kOut / "tap" / "hashes.csv").size() == 10001);
}

VSS_TEST_MAIN
