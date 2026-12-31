// I2-1a: load-time state check (contract C2.26, ADR-001 §3 "State validity at load") and hook 18
// (Sim::load_snapshot_unchecked, test builds only). Endpoint tests per plan rev 2 §2.1 and ADR rev 10 A9-L3.
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "test_util.hpp"
#include "vss_test.hpp"

using namespace vss;
namespace fs = std::filesystem;

static const double kInf = std::numeric_limits<double>::infinity();
static const double kNaN = std::numeric_limits<double>::quiet_NaN();

static std::string bnr34() { return std::string(VSS_TESTS_DIR) + "/../../packages/bnr34_vspec2_2000"; }

static std::string g17(double x) {
    char b[40];
    std::snprintf(b, sizeof b, "%.17g", x);
    return b;
}

static bool has(const std::string& s, const std::string& sub) { return s.find(sub) != std::string::npos; }

// A loaded BNR34 Sim at idle_warm and its state as a vss.state document.
static nlohmann::json bnr34_state(Sim& sim) {
    const auto r = sim.load(bnr34());
    if (!r.ok) throw std::runtime_error("BNR34 load failed");
    std::string err;
    if (!sim.reset("idle_warm", &err)) throw std::runtime_error("idle_warm refused: " + err);
    return sim.state_json("chk", "C2.26 endpoint test state");
}

static nlohmann::json prescribed_state(Sim& sim) {
    vss_test::load_fixture(sim);
    return sim.state_json("chk", "C2.26 endpoint test state");
}

// Writes j; a field set to the marker 1.25e300 is written as the raw JSON text `raw`. JSON has no NaN or Inf
// literal, and the parser (nlohmann 3.11.3) refuses an overflowing number such as 1e400 with error 406, so a state
// file can never carry a non-finite value: the C2.26 non-finite check is reached only by an in-memory state.
static const double kMarker = 1.25e300;
static std::string write(const nlohmann::json& j, const std::string& name, const std::string& raw = "") {
    std::string text = j.dump(2);
    if (!raw.empty()) {
        const std::string m = nlohmann::json(kMarker).dump();
        const auto at = text.find(m);
        if (at == std::string::npos || text.find(m, at + 1) != std::string::npos)
            throw std::runtime_error("marker not found exactly once");
        text.replace(at, m.size(), raw);
    }
    const std::string path = std::string(VSS_BINARY_TESTS_DIR) + "/state_check_" + name + ".json";
    std::ofstream(path, std::ios::binary) << text;
    return path;
}

static nlohmann::json& at(nlohmann::json& j, const std::string& dotted) {
    const auto d = dotted.find('.');
    return d == std::string::npos ? j[dotted] : j[dotted.substr(0, d)][dotted.substr(d + 1)];
}

// Loads path on a fresh Sim of the same package; returns "" on success, else the error.
static std::string load(const std::string& pkg, const std::string& path, bool unchecked = false) {
    Sim s;
    s.load(pkg);
    std::string err;
    const bool ok = unchecked ? s.load_snapshot_unchecked(path, &err) : s.load_snapshot(path, &err);
    return ok ? "" : (err.empty() ? "(refused, no message)" : err);
}

TEST("shipped and test package states load under the C2.26 check") {
    Sim b;
    CHECK(b.load(bnr34()).ok);
    std::string err;
    for (const char* id : {"engine_off", "idle_warm"}) CHECK_MSG(b.reset(id, &err), "BNR34 %s: %s", id, err.c_str());
    Sim p;
    vss_test::load_fixture(p);
    for (const auto& [id, path] : p.package().initial_states) CHECK_MSG(p.reset(id, &err), "%s: %s", id.c_str(), err.c_str());
}

TEST("omega endpoints: limit and +-0.0 accepted; nextafter(limit, +inf) and nextafter(0, -inf) refused") {
    for (int mv = 0; mv < 2; ++mv) {
        Sim sim;
        nlohmann::json j = mv ? bnr34_state(sim) : prescribed_state(sim);
        const std::string pkg = mv ? bnr34() : vss_test::pkg("prescribed");
        const char* tag = mv ? "BNR34" : "prescribed";
        for (double w : {kOverspeedOmega, 0.0, -0.0}) {
            j["omega"] = w;
            const std::string e = load(pkg, write(j, "w_ok"));
            CHECK_MSG(e.empty(), "%s omega %s refused: %s", tag, g17(w).c_str(), e.c_str());
        }
        const double over = std::nextafter(kOverspeedOmega, kInf);
        j["omega"] = over;
        std::string e = load(pkg, write(j, "w_over"));
        CHECK_MSG(has(e, "omega = " + g17(over)) && has(e, "overspeed limit " + g17(kOverspeedOmega)), "%s: %s", tag, e.c_str());
        std::printf("  %s: %s\n", tag, e.c_str());
        const double neg = std::nextafter(0.0, -kInf);
        j["omega"] = neg;
        e = load(pkg, write(j, "w_neg"));
        // The state schema (minimum 0) refuses it first; the message names field, limit and value.
        CHECK_MSG(has(e, "/omega") && has(e, "minimum 0") && has(e, g17(neg)), "%s: %s", tag, e.c_str());
        std::printf("  %s: %s\n", tag, e.c_str());
        // The loader's own clamp check, on the in-memory state.
        SimState s = sim.state();
        s.crank.omega = neg;
        const auto v = state_check(s, sim.model(), sim.mv_config(), true);
        CHECK(v.size() == 1 && has(v[0], "omega = " + g17(neg)) && has(v[0], "clamp limit 0"));
        s.crank.omega = -0.0;
        CHECK(state_check(s, sim.model(), sim.mv_config(), true).empty());
    }
}

TEST("p_m endpoint: the plenum floor accepted; nextafter(floor, 0) refused (BNR34)") {
    Sim sim;
    nlohmann::json j = bnr34_state(sim);
    const double floor = sim.mv_config().mv.p_floor;
    CHECK(floor > 0);
    j["p_m"] = floor;
    std::string e = load(bnr34(), write(j, "pm_ok"));
    CHECK_MSG(e.empty(), "%s", e.c_str());
    const double below = std::nextafter(floor, 0.0);
    j["p_m"] = below;
    e = load(bnr34(), write(j, "pm_low"));
    CHECK_MSG(has(e, "p_m = " + g17(below)) && has(e, "plenum floor " + g17(floor)), "%s", e.c_str());
    std::printf("  %s\n", e.c_str());
}

TEST("I_idle endpoints: A_min - A0 and A_max - A0 accepted; nextafter outside each refused (BNR34)") {
    Sim sim;
    nlohmann::json j = bnr34_state(sim);
    const auto& c = sim.mv_config().ecu;
    const double lo = c.A_min - c.A0, hi = c.A_max - c.A0;
    for (double v : {lo, hi}) {
        j["ecu"]["I_idle"] = v;
        const std::string e = load(bnr34(), write(j, "ii_ok"));
        CHECK_MSG(e.empty(), "I_idle %s: %s", g17(v).c_str(), e.c_str());
    }
    for (double v : {std::nextafter(lo, -kInf), std::nextafter(hi, kInf)}) {
        j["ecu"]["I_idle"] = v;
        const std::string path = write(j, "ii_bad");
        const std::string e = load(bnr34(), path);
        CHECK_MSG(has(e, "ecu.I_idle = " + g17(v)) && has(e, "[" + g17(lo) + ", " + g17(hi) + "]"), "%s", e.c_str());
        // Hook 18 keeps the I_idle range check.
        CHECK(has(load(bnr34(), path, true), "ecu.I_idle"));
        std::printf("  %s\n", e.c_str());
    }
}

TEST("non-finite: +-Inf (1e400) in every carried value refused at parse; NaN, +Inf, -Inf refused by state_check") {
    Sim sim;
    const nlohmann::json base = bnr34_state(sim);
    const std::vector<std::string> fields = {"theta.frac", "omega", "p_m", "p_b", "ecu.I_idle", "dyno.setpoint",
                                             "dyno.integrator", "dyno.ramp", "pedals.ramp", "pedals.analog_applied",
                                             "pedals.analog_carry"};
    for (const auto& f : fields) {
        for (const char* raw : {"1e400", "-1e400"}) {
            nlohmann::json j = base;
            at(j, f) = kMarker;
            const std::string e = load(bnr34(), write(j, "inf", raw));
            // Refused by the JSON parser (number overflow), before schema, layout and the state check.
            CHECK_MSG(has(e, "not valid JSON") && has(e, "number overflow"), "%s = %s: '%s'", f.c_str(), raw, e.c_str());
            if (f == "omega" && raw[0] == '1') std::printf("  %s = %s: %s\n", f.c_str(), raw, e.c_str());
        }
    }
    // omega = +Inf is refused as non-finite only, before the overspeed test (A9-L3).
    {
        SimState s = sim.state();
        s.crank.omega = kInf;
        const auto e = state_check(s, sim.model(), sim.mv_config(), true);
        CHECK(e.size() == 1 && has(e[0], "omega = inf is not finite") && !has(e[0], "overspeed"));
        s.crank.omega = -kInf;
        const auto e2 = state_check(s, sim.model(), sim.mv_config(), true);
        CHECK(e2.size() == 1 && has(e2[0], "omega = -inf is not finite") && !has(e2[0], "clamp"));
    }
    // NaN has no JSON form, so it is checked on the in-memory state: every carried double, on its own.
    auto set = [](SimState& s, const std::string& f, double v) {
        if (f == "theta.frac") s.crank.theta.frac = v;
        else if (f == "omega") s.crank.omega = v;
        else if (f == "p_m") s.p_m = v;
        else if (f == "p_b") s.p_b = v;
        else if (f == "ecu.I_idle") s.ecu.I_idle = v;
        else if (f == "dyno.setpoint") s.dyno.setpoint = v;
        else if (f == "dyno.integrator") s.dyno.I = v;
        else if (f == "dyno.ramp") s.dyno.ramp = v;
        else if (f == "pedals.ramp") s.pedals.ramp = v;
        else if (f == "pedals.analog_applied") s.pedals.analog_applied = v;
        else if (f == "pedals.analog_carry") s.pedals.analog_carry = v;
    };
    for (const auto& f : fields)
        for (double v : {kNaN, kInf, -kInf}) {
            SimState s = sim.state();
            set(s, f, v);
            const auto e = state_check(s, sim.model(), sim.mv_config(), true);
            CHECK_MSG(e.size() == 1 && e[0].rfind(f + " = " + g17(v) + " is not finite", 0) == 0, "%s = %s: %zu messages%s%s",
                      f.c_str(), g17(v).c_str(), e.size(), e.empty() ? "" : ", first: ", e.empty() ? "" : e[0].c_str());
        }
    CHECK(state_check(sim.state(), sim.model(), sim.mv_config(), true).empty());
}

TEST("every failed check is listed, in order: nonfinite, omega < 0, overspeed, plenum floor, I_idle") {
    Sim sim;
    nlohmann::json j = bnr34_state(sim);
    const auto& c = sim.mv_config();
    j["omega"] = std::nextafter(kOverspeedOmega, kInf);
    j["p_m"] = std::nextafter(c.mv.p_floor, 0.0);
    j["ecu"]["I_idle"] = std::nextafter(c.ecu.A_max - c.ecu.A0, kInf);
    const std::string e = load(bnr34(), write(j, "multi"));
    const auto b = e.find("omega = "), d = e.find("p_m = "), f = e.find("ecu.I_idle = ");
    CHECK_MSG(b != std::string::npos && d != std::string::npos && f != std::string::npos && b < d && d < f &&
                  has(e, "overspeed") && has(e, "plenum floor"),
              "%s", e.c_str());
    std::printf("  %s\n", e.c_str());
    // In-memory: omega < 0 sits between nonfinite and the plenum floor.
    SimState s = sim.state();
    s.p_b = kNaN;
    s.dyno.setpoint = kInf;
    s.crank.omega = -1.0;
    s.p_m = std::nextafter(c.mv.p_floor, 0.0);
    s.ecu.I_idle = 1.0;
    const auto v = state_check(s, sim.model(), c, true);
    CHECK(v.size() == 5 && has(v[0], "p_b = nan") && has(v[1], "dyno.setpoint = inf") && has(v[2], "clamp limit") &&
          has(v[3], "plenum floor") && has(v[4], "ecu.I_idle = 1 "));
    s.crank.omega = kOverspeedOmega + 1.0;
    const auto v2 = state_check(s, sim.model(), c, true);
    CHECK(v2.size() == 5 && has(v2[2], "overspeed limit"));
}

TEST("reset() applies the same check to a package initial state") {
    // A copy of the BNR34 package (test-only types may only load from core/tests) with its parameter references made
    // absolute and its engine_off state above the overspeed limit.
    const fs::path src = fs::path(bnr34()), dst = fs::path(VSS_BINARY_TESTS_DIR) / "state_check_pkg";
    fs::remove_all(dst);
    fs::copy(src, dst, fs::copy_options::recursive);
    nlohmann::json v;
    {
        std::ifstream in(dst / "vehicle.json", std::ios::binary);
        v = nlohmann::json::parse(in);
    }
    const std::string params = fs::absolute(src / v["parameters"].get<std::string>()).lexically_normal().generic_string();
    v["parameters"] = params;
    v["sources"] = params + "#/sources";
    std::ofstream(dst / "vehicle.json", std::ios::binary) << v.dump(2);
    Sim b;
    CHECK(b.load(bnr34()).ok);
    const fs::path rel = fs::relative(b.package().initial_states.at("engine_off"), src);
    nlohmann::json j;
    {
        std::ifstream in(dst / rel, std::ios::binary);
        j = nlohmann::json::parse(in);
    }
    j["omega"] = std::nextafter(kOverspeedOmega, kInf);
    std::ofstream(dst / rel, std::ios::binary) << j.dump(2);
    Sim q;
    const auto r = q.load(dst.string());
    CHECK_MSG(r.ok, "copied package refused: %s", r.errors.empty() ? "" : r.errors.front().c_str());
    if (r.ok) {
        std::string err;
        CHECK_MSG(!q.reset("engine_off", &err) && has(err, "overspeed limit"), "%s", err.c_str());
        std::printf("  reset: %s\n", err.c_str());
    }
}

TEST("hook 18: skips the fault-guard and clamp invariants only; schema, layout and I_idle still apply") {
    Sim sim;
    nlohmann::json j = bnr34_state(sim);
    const auto& c = sim.mv_config();
    j["omega"] = kOverspeedOmega + 0.05;
    j["p_m"] = std::nextafter(c.mv.p_floor, 0.0);
    std::string path = write(j, "h18_guard");
    CHECK(!load(bnr34(), path).empty());
    CHECK_MSG(load(bnr34(), path, true).empty(), "%s", load(bnr34(), path, true).c_str());
    // Schema still applies (omega < 0 is a schema refusal in a file) and so does the layout.
    nlohmann::json k = bnr34_state(sim);
    k["omega"] = -1.0;
    CHECK(has(load(bnr34(), write(k, "h18_neg"), true), "minimum 0"));
    CHECK(has(load(vss_test::pkg("prescribed"), write(bnr34_state(sim), "h18_layout"), true), "hash_layout"));
    // In memory: guard_invariants = false skips nonfinite, omega < 0, overspeed and floor, keeps I_idle.
    SimState s = sim.state();
    s.crank.omega = -1.0;
    s.p_b = kNaN;
    CHECK(state_check(s, sim.model(), c, false).empty());
    s.ecu.I_idle = kNaN;
    const auto v = state_check(s, sim.model(), c, false);
    CHECK(v.size() == 1 && has(v[0], "ecu.I_idle = nan"));
}

VSS_TEST_MAIN
