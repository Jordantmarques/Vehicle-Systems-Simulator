// I1b step 4: the BNR34 package through Sim (loader, signals and snapshot, describe, hash layout 2, dyno commands,
// fault guard and hook 16, replay with fault records, state files, negative packages, I1a layout 1 kept).
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "m1_replica.hpp"
#include "test_util.hpp"
#include "vss/replay.hpp"
#include "vss/timecontrol.hpp"
#include "vss_test.hpp"

using namespace vss;
namespace fs = std::filesystem;

static std::string bnr34() { return std::string(VSS_TESTS_DIR) + "/../../packages/bnr34_vspec2_2000"; }

static void load_bnr34(Sim& sim, const char* state = "engine_off") {
    const auto r = sim.load(bnr34());
    if (!r.ok) {
        for (auto& e : r.errors) std::printf("  %s\n", e.c_str());
        throw std::runtime_error("BNR34 load failed");
    }
    std::string err;
    if (!sim.reset(state, &err)) throw std::runtime_error("reset failed: " + err);
}

static bool any_contains(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& e : v)
        if (e.find(s) != std::string::npos) return true;
    return false;
}

// engine_off -> start (1.5 s) -> run, as the idle_warm scenario.
static void start_engine(Sim& sim) {
    vss_test::submit(sim, 0, Channel::Ignition, 1);
    vss_test::submit(sim, sim.ticks_for(1.5), Channel::Ignition, 2);
}

TEST("BNR34 loads: mean-value model, layout 2, lambda_max 7325.4 1/s, n_sub 8, speed source 'engine'") {
    Sim sim;
    load_bnr34(sim);
    std::printf("  lambda_max %.2f 1/s, n_sub %d (%s), layout %d\n", sim.lambda_max(), sim.n_sub(), sim.n_sub_source(),
                sim.hash_layout());
    CHECK(sim.model() == EngineModel::MeanValue && sim.hash_layout() == 2);
    CHECK(std::fabs(sim.lambda_max() - 7325.4) < 0.1 && sim.n_sub() == 8 && std::string(sim.n_sub_source()) == "load");
    CHECK(sim.package().speed_source >= 0 && sim.package().components[sim.package().speed_source].id == "engine");
    // dt 2 ms: lambda_max dt = 14.65 > 8, so the load-time n_sub follows the ADR formula.
    CHECK(sim.set_dt(0.002) && sim.n_sub() == 15);
    CHECK(sim.set_dt(0.001) && sim.n_sub() == 8);
    Sim p;
    vss_test::load_fixture(p);
    CHECK(p.hash_layout() == 1 && p.lambda_max() == 5.0 && p.n_sub() == 8);
}

TEST("generic snapshot: signal set equals the single-writer table (40 BNR34, 17 test package), unique, finite") {
    Sim sim;
    load_bnr34(sim, "idle_warm");
    const auto s = sim.snapshot();
    std::set<std::string> names;
    bool finite = true;
    for (const auto& [n, v] : s.signals) {
        names.insert(n);
        finite = finite && std::isfinite(v);
    }
    CHECK(s.signals.size() == 40 && names.size() == 40 && sim.package().signals.size() == 40);
    for (size_t i = 0; i < s.signals.size(); ++i) CHECK(s.signals[i].first == sim.package().signals[i].first);
    CHECK(finite);
    CHECK(names.count("sim.fault") && names.count("engine.W_clamp") && names.count("vehicle.speed") && names.count("events.*"));
    Sim p;
    vss_test::load_fixture(p);
    const auto ps = p.snapshot();
    CHECK(ps.signals.size() == 17 && p.package().signals.size() == 17);
    // TimeControl fills sim.*: the selected rate is kept while paused (C2.17).
    ManualClock clk;
    TimeControl tc(sim, clk);
    CHECK(tc.set_rate(0.25));
    tc.pause();
    const auto t = tc.snapshot();
    CHECK(t.signal("sim.rate") == 0.25 && t.signal("sim.paused") == 1.0 && t.signal("sim.theta_star") == sim.state().crank.theta.radians());
}

TEST("describe(): package, components with speed source, 40 signals with writers, lambda_max, layout 2 fields") {
    Sim sim;
    load_bnr34(sim);
    const auto d = sim.describe();
    CHECK(d["engine_model"] == "ice.mean_value@1" && d["hash_layout"] == 2 && d["signal_count"] == 40);
    CHECK(d["n_sub"] == 8 && d["n_sub_source"] == "load" && std::fabs(d["lambda_max"].get<double>() - 7325.4) < 0.1);
    int sources = 0;
    for (const auto& c : d["components"]) sources += c["speed_source"].get<bool>() ? 1 : 0;
    CHECK(sources == 1);
    const auto f = d["hashed_fields"];
    std::printf("  layout 2: %zu hashed fields\n", f.size());
    // tick, theta(2), omega, p_m, p_b, I_idle, cutting, fuel_cut, mode, setpoint, I, ignition, engine_on, ramp,
    // 8 pedal fields, 54 event slots, rng = 78
    CHECK(f.size() == 78 && f[4] == "p_m" && f[12] == "ignition" && f[13] == "ecu.engine_on" && f[14] == "dyno.ramp" &&
          f[77] == "rng");
    bool writer_ok = false;
    for (const auto& s : d["signals"]) writer_ok = writer_ok || (s["name"] == "sim.fault" && s["writer"] == "core.sched");
    CHECK(writer_ok);
}

TEST("start from engine_off through commands: idle at 950 rpm, signals consistent, hook 11 sensitivity of every field") {
    Sim sim;
    load_bnr34(sim);
    start_engine(sim);
    CHECK(sim.advance(sim.ticks_for(15.0)) == 15000);
    const auto s = sim.snapshot();
    std::printf("  t 15 s: %.3f rpm, p_m %.3f kPa, A_idle %.4e, T_brake %.4f N m\n", s.rpm, s.signal("engine.p_manifold") / 1000,
                s.signal("ecu.idle_area"), s.signal("engine.T_brake"));
    CHECK(std::fabs(s.rpm - 950) < 5 && s.signal("ecu.idle_active") == 1.0 && s.signal("ecu.fuel_cut") == 0.0);
    CHECK(std::fabs(s.signal("engine.P_brake") - s.signal("engine.T_brake") * s.omega) < 1e-9);  // C3
    CHECK(sim.event_log().total() > 0);
    // Every hashed field changes H (hook 11).
    const auto names = sim.hashed_field_names();
    int insensitive = 0;
    for (size_t i = 0; i < names.size(); ++i) {
        Sim t;
        load_bnr34(t);
        const auto h0 = t.state_hash();
        t.perturb_hashed_field(i);
        if (t.state_hash() == h0) {
            ++insensitive;
            std::printf("  insensitive: %s\n", names[i].c_str());
        }
    }
    CHECK(insensitive == 0);
}

TEST("determinism: two runs with the same inputs give the same H every tick (layout 2)") {
    Sim a, b;
    load_bnr34(a);
    load_bnr34(b);
    for (Sim* s : {&a, &b}) {
        start_engine(*s);
        vss_test::submit(*s, 3000, Channel::AcceleratorAnalog, 1.0);
        vss_test::submit(*s, 4000, Channel::AcceleratorAnalog, 0.0);
    }
    int diff = 0;
    for (int k = 0; k < 6000; ++k) {
        a.advance(1);
        b.advance(1);
        diff += a.state_hash() != b.state_hash();
    }
    CHECK(diff == 0);
}

TEST("dyno commands: mode then setpoint (rpm), C1 through Sim; same mode is a no-op; setpoint before mode is reset") {
    Sim sim;
    load_bnr34(sim, "idle_warm");
    vss_test::submit(sim, 0, Channel::DynoMode, 2);
    vss_test::submit(sim, 0, Channel::DynoSetpoint, 4400);
    vss_test::submit(sim, 0, Channel::AcceleratorAnalog, 1.0);
    sim.advance(10000);
    double t = 0;
    for (int i = 0; i < 1000; ++i) {
        sim.advance(1);
        t += sim.snapshot().signal("dyno.T_load");
    }
    t /= 1000;
    std::printf("  C1 via Sim: T_load %.4f N m (%+.4f %%), %.4f rpm\n", t, 100 * (t - 392) / 392, sim.snapshot().rpm);
    CHECK(std::fabs(t - 392) / 392 < 0.01);
    const double I = sim.state().dyno.I, sp = sim.state().dyno.setpoint;
    vss_test::submit(sim, sim.tick(), Channel::DynoMode, 2);  // C2.20 (3): same mode, no-op
    sim.advance(1);
    CHECK(sim.state().dyno.setpoint == sp && sim.state().dyno.I != 0.0 && std::fabs(sim.state().dyno.I - I) < 1.0);
    // Setpoint before the mode in the same tick: the mode entry resets it (constant_torque default 0 N m).
    vss_test::submit(sim, sim.tick(), Channel::DynoSetpoint, 100);
    vss_test::submit(sim, sim.tick(), Channel::DynoMode, 1);
    sim.advance(1);
    CHECK(sim.state().dyno.mode == 1 && sim.state().dyno.setpoint == 0.0 && sim.state().dyno.ramp > 0.0);
    CHECK(!sim.submit({sim.tick(), Channel::DynoMode, 4}).empty());
    Sim p;
    vss_test::load_fixture(p);
    CHECK(!p.submit({0, Channel::DynoMode, 1}).empty());  // no dyno component in the test package
}

TEST("hook 16 fault injection: the tick is rejected, state restored, halted; replay reproduces the fault record") {
    Sim sim;
    load_bnr34(sim, "idle_warm");
    CHECK(sim.set_test_switches({"--inject-fault=500:overspeed"}));
    sim.advance(499);
    const auto h499 = sim.state_hash();
    const auto ev499 = sim.event_log().total();
    CHECK(sim.advance(1000) == 1);
    CHECK(sim.faulted() && sim.fault() == Fault::Overspeed && sim.fault_tick() == 500 && sim.tick() == 500);
    sim.advance(1);  // tick 500 is rejected
    CHECK(sim.tick() == 500 && sim.state_hash() != h499);  // H after tick 499 is the last accepted one
    CHECK(sim.advance(10) == 0 && sim.snapshot().signal("sim.fault") == static_cast<double>(Fault::Overspeed));
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    CHECK(tc.step_angle(kDeg).status == StepStatus::Faulted);
    CHECK(tc.advance_until_angle(sim.state().crank.theta.plus(1.0)).status == StepStatus::Faulted);
    {  // R11 L-2: TimeControl::advance on a faulted Sim gives "faulted" with 0 ticks
        const auto ar = tc.advance(100);
        CHECK(ar.status == StepStatus::Faulted && ar.ticks_run == 0 && ar.k_end == 500 &&
              std::string(step_status_name(ar.status)) == "faulted");
    }
    std::string err;
    CHECK(sim.reset("idle_warm", &err) && !sim.faulted());
    {  // and when the fault happens during the call: the ticks accepted before it, then "faulted"
        ManualClock clk2;
        TimeControl tc2(sim, clk2);
        const auto ar = tc2.advance(1000);
        CHECK(ar.status == StepStatus::Faulted && ar.ticks_run == 500 && sim.fault_tick() == 500);
        CHECK(sim.reset("idle_warm", &err) && !sim.faulted());
    }
    (void)ev499;

    // Recording with a fault, then headless replay.
    const std::string path = std::string(VSS_BINARY_TESTS_DIR) + "/bnr34_fault.replay.jsonl";
    Sim r;
    load_bnr34(r, "idle_warm");
    CHECK(r.set_test_switches({"--inject-fault=250"}));
    {
        Recorder rec;
        CHECK(rec.open(r, path));
        vss_test::submit(r, 10, Channel::AcceleratorAnalog, 0.5);
        r.advance(1000);
        rec.close();
    }
    CHECK(r.fault_tick() == 250 && r.fault() == Fault::Nonfinite);
    ReplayFile f;
    CHECK(read_replay(path, f, &err) && f.fault_tick == 250 && f.fault == "nonfinite" && f.end_tick == 250);
    CHECK(f.hashes.count(249) == 1);  // H of the last accepted tick, written with the fault record
    Sim q;
    q.load(bnr34());
    const auto res = replay_headless(q, path);
    for (const auto& e : res.errors) std::printf("  replay error: %s\n", e.c_str());
    CHECK(res.ok() && res.check.hashes_checked == 3 && q.faulted() && q.fault_tick() == 250);
    // Without the switch the fault does not recur: the replay fails.
    std::ifstream in(path, std::ios::binary);
    std::string first, rest, line;
    std::getline(in, first);
    while (std::getline(in, line)) rest += line + "\n";
    auto h = nlohmann::json::parse(first);
    h["test_switches"] = nlohmann::json::array();
    const std::string path2 = std::string(VSS_BINARY_TESTS_DIR) + "/bnr34_fault_noswitch.replay.jsonl";
    std::ofstream(path2, std::ios::binary) << h.dump() << "\n" << rest;
    Sim q2;
    q2.load(bnr34());
    const auto res2 = replay_headless(q2, path2);
    CHECK(!res2.ok() && any_contains(res2.errors, "did not recur"));
}

TEST("real overspeed: WOT without the limiter (hook 12) trips the 9,000 rpm guard; state is the last accepted tick") {
    Sim sim;
    load_bnr34(sim, "idle_warm");
    CHECK(sim.set_test_switches({"--no-limiter"}));
    vss_test::submit(sim, 0, Channel::AcceleratorAnalog, 1.0);
    const auto ran = sim.advance(20000);
    std::printf("  overspeed after %lld ticks at %.2f rpm (%s)\n", static_cast<long long>(ran), sim.snapshot().rpm,
                sim.fault_reason().c_str());
    CHECK(sim.fault() == Fault::Overspeed && sim.snapshot().rpm <= 9000.0 && sim.snapshot().rpm > 8900.0);
}

TEST("hook 12 freezes: --freeze-idle-pi holds A_idle and I_idle; --freeze-dyno-pi holds T_load") {
    Sim sim;
    load_bnr34(sim, "idle_warm");
    CHECK(sim.set_test_switches({"--freeze-idle-pi", "--freeze-dyno-pi"}));
    const double A = sim.snapshot().signal("ecu.idle_area"), I = sim.state().ecu.I_idle;
    vss_test::submit(sim, 100, Channel::AcceleratorAnalog, 0.05);
    vss_test::submit(sim, 600, Channel::AcceleratorAnalog, 0.0);
    double maxdA = 0, maxT = 0;
    for (int i = 0; i < 3000; ++i) {
        sim.advance(1);
        const auto s = sim.snapshot();
        maxdA = std::max(maxdA, std::fabs(s.signal("ecu.idle_area") - A));
        maxT = std::max(maxT, s.signal("dyno.T_load"));
    }
    CHECK(maxdA == 0.0 && sim.state().ecu.I_idle == I && maxT == 0.0);
    Sim sh;
    load_bnr34(sh);
    CHECK(!sh.set_test_switches({"--bogus"}) && !sh.set_test_switches({"--inject-fault=x"}) &&
          !sh.set_test_switches({"--inject-fault=5:melt"}));
}

// R11b, production Sim paths: stage-only overspeed crossings, certified by the guard-free replica (m1_replica.hpp),
// rejected by the Sim with the whole state (hash layout 1 or 2, including the event-detector slots), the event log
// and the tick restored. With the RHS-evaluation guard removed (mutant) the tick-end check passes and these fail.
static std::string write_state(const nlohmann::json& j, const char* name) {
    const std::string path = std::string(VSS_BINARY_TESTS_DIR) + "/" + name;
    std::ofstream(path, std::ios::binary) << j.dump(2);
    return path;
}

static void check_rejected_and_restored(Sim& sim, const char* what) {
    const auto h0 = sim.state_hash();
    const auto k0 = sim.tick();
    const auto ev0 = sim.event_log().total();
    CHECK_MSG(sim.advance(1) == 0 && sim.faulted() && sim.fault() == Fault::Overspeed && sim.fault_tick() == k0,
              "%s: not rejected as overspeed (fault %s)", what, fault_name(sim.fault()));
    CHECK_MSG(sim.state_hash() == h0 && sim.tick() == k0 && sim.event_log().total() == ev0 &&
                  sim.snapshot().events.empty(),
              "%s: state, tick or events not restored", what);
}

TEST("M-1 (R11b): Sim mean-value path rejects a stage-only overspeed crossing; state, events restored") {
    Sim run;
    load_bnr34(run, "idle_warm");
    CHECK(run.set_test_switches({"--no-limiter"}));
    vss_test::submit(run, 0, Channel::AcceleratorAnalog, 1.0);
    run.advance(400);  // WOT, boost building, about 4,000 rpm
    nlohmann::json j = run.state_json("m1", "R11b M-1 test state");
    const SimState st = run.state();
    const double alpha = run.snapshot().accelerator;
    MvSwitches sw;
    sw.ecu.no_limiter = true;
    auto rep = [&](double w) {
        MvFullState s{st.crank.theta, w, st.p_m, st.p_b, st.ecu, st.dyno};
        return vss_test::mv_replica(run.mv_config(), s, alpha, static_cast<Ignition>(st.ignition), run.dt(), run.n_sub(),
                                    sw);
    };
    CHECK(alpha == 1.0);
    // The replica reproduces the Sim's next tick bit for bit.
    {
        const double w_end = rep(st.crank.omega).omega_end;
        run.advance(1);
        CHECK(run.state().crank.omega == w_end);
    }
    const double w = vss_test::find_stage_only_crossing(rep, kOverspeedOmega - 5.0, kOverspeedOmega + 5.0);
    CHECK(w > 0);
    const auto t = rep(w);
    std::printf("  BNR34: omega0 = limit %+.3e, stage max = limit %+.3e, substep ends max = limit %+.3e rad/s\n",
                w - kOverspeedOmega, t.stage_max - kOverspeedOmega, t.end_max - kOverspeedOmega);
    CHECK(t.stage_max > kOverspeedOmega && t.end_max < kOverspeedOmega && t.omega_end < kOverspeedOmega);
    j["omega"] = w;
    const std::string path = write_state(j, "m1_bnr34_state.json");
    Sim sim;
    sim.load(bnr34());
    std::string err;
    // C2.26: limit - 0.465 rad/s is inside the invariants, so the shipped loader accepts it (and so does hook 18).
    CHECK(w < kOverspeedOmega);
    {
        Sim h;
        h.load(bnr34());
        CHECK(h.load_snapshot_unchecked(path, &err) && h.state_hash() == [&] {
            Sim n;
            n.load(bnr34());
            std::string e2;
            return n.load_snapshot(path, &e2) ? n.state_hash() : 0ULL;
        }());
    }
    CHECK(sim.load_snapshot(path, &err) && sim.set_test_switches({"--no-limiter"}));
    CHECK(sim.state().crank.omega == w && sim.state().p_m == st.p_m);
    check_rejected_and_restored(sim, "BNR34");
}

TEST("M-1 (R11b): Sim prescribed path rejects a stage-only overspeed crossing; state, events restored") {
    // The prescribed law relaxes towards at most 694 rad/s, so from a loaded speed just above the limit the first
    // stage is above it and every substep end (about 0.5 rad/s lower per substep at pedal 0) and the tick end are below it.
    Sim sim;
    vss_test::load_fixture(sim);
    nlohmann::json j = sim.state_json("m1", "R11b M-1 test state");
    const double w = kOverspeedOmega + 0.05;
    const double target = kPrescribedOmegaIdle + kPrescribedGain * sim.snapshot().accelerator;
    const auto t = vss_test::prescribed_replica(w, target, kPrescribedTau, sim.dt(), sim.n_sub());
    std::printf("  prescribed: omega0 = limit %+.3e, substep ends max = limit %+.3e, tick end = limit %+.3e rad/s\n",
                w - kOverspeedOmega, t.end_max - kOverspeedOmega, t.omega_end - kOverspeedOmega);
    CHECK(t.stage_max > kOverspeedOmega && t.end_max < kOverspeedOmega && t.omega_end < kOverspeedOmega);
    // Replica fidelity on a non-faulting tick of the same path.
    {
        Sim f;
        vss_test::load_fixture(f);
        const auto r = vss_test::prescribed_replica(f.state().crank.omega, target, kPrescribedTau, f.dt(), f.n_sub());
        f.advance(1);
        CHECK(f.state().crank.omega == r.omega_end);
    }
    j["omega"] = w;
    const std::string path = write_state(j, "m1_prescribed_state.json");
    std::string err;
    // C2.26 (ADR rev 10 A9-M1): the shipped loader refuses this state (omega above the limit); hook 18 loads it.
    CHECK(!sim.load_snapshot(path, &err) && err.find("overspeed") != std::string::npos);
    CHECK(sim.load_snapshot_unchecked(path, &err));
    CHECK(sim.state().crank.omega == w);
    check_rejected_and_restored(sim, "prescribed");
}

TEST("state files: state_json round-trips through load_snapshot with the same H; layout mismatch refused") {
    Sim sim;
    load_bnr34(sim);
    start_engine(sim);
    sim.advance(5000);
    const std::string path = std::string(VSS_BINARY_TESTS_DIR) + "/bnr34_state.json";
    std::ofstream(path, std::ios::binary) << sim.state_json("t", "test").dump(2);
    Sim b;
    b.load(bnr34());
    std::string err;
    CHECK(b.load_snapshot(path, &err) && b.state_hash() == sim.state_hash());
    // A layout-1 state on the BNR34 package and a layout-2 state on the test package are refused.
    CHECK(!b.load_snapshot(vss_test::pkg("prescribed") + "/states/prescribed.json", &err) &&
          err.find("hash_layout") != std::string::npos);
    Sim p;
    vss_test::load_fixture(p);
    CHECK(!p.load_snapshot(path, &err) && err.find("hash_layout") != std::string::npos);
}

TEST("negative packages: two speed sources, none, declared mismatch, duplicate writer") {
    Package p;
    auto r = load_package(vss_test::pkg("two_speed_sources"), p);
    CHECK(!r.ok && any_contains(r.errors, "more than one component provides crank.speed_source") &&
          any_contains(r.errors, "'engine2'"));
    r = load_package(vss_test::pkg("no_speed_source"), p);
    CHECK(!r.ok && any_contains(r.errors, "no component provides crank.speed_source"));
    r = load_package(vss_test::pkg("declared_mismatch"), p);
    CHECK(!r.ok && any_contains(r.errors, "declares capability crank.speed_source, but none of its component types"));
    r = load_package(vss_test::pkg("dup_writer"), p);
    CHECK(!r.ok && any_contains(r.errors, "'driver.accelerator' has two writers") &&
          !any_contains(r.errors, "crank.speed_source"));
    for (const auto& e : r.errors) std::printf("  dup_writer: %s\n", e.c_str());
    r = load_package(vss_test::pkg("dyno_without_mv"), p);  // C2.22 (R11 L-4)
    CHECK(!r.ok && any_contains(r.errors, "'dyno' (dyno.absorber@1) need an ice.mean_value component") &&
          r.errors.size() == 1);
    for (const auto& e : r.errors) std::printf("  dyno_without_mv: %s\n", e.c_str());
    r = load_package(vss_test::pkg("fault_writer"), p);
    CHECK(!r.ok && any_contains(r.errors, "'sim.fault' has two writers: 'core.sched' and 'component faulty"));
}

// D7 (engineering rev 7 §7) and D1-D3 as in the spec's F-1 table (inputs at 0.5 s), from idle_warm.
struct OverrunCase {
    const char* name;
    std::vector<InputCommand> in;  // ticks
    double seconds;
    bool ign_off;
};
struct OverrunResult {
    bool fault = false;
    double min_pm = 1e9, min_pm_rpm = 0, lowest_rpm = 1e9, min_area = 1e9, end_rpm = 0;
    double back_within = -1;  // first time after which |N - 950| <= 50 holds to the end
};
static OverrunResult run_case(const OverrunCase& c, double A_min) {
    Sim sim;
    load_bnr34(sim, "idle_warm");
    for (const auto& i : c.in) vss_test::submit(sim, i.tick, i.channel, i.value);
    OverrunResult r;
    const auto n = sim.ticks_for(c.seconds);
    double last_out = -1;
    for (std::int64_t k = 0; k < n; ++k) {
        if (sim.advance(1) == 0) {
            r.fault = true;
            break;
        }
        const auto s = sim.snapshot();
        if (sim.state().p_m < r.min_pm) {
            r.min_pm = sim.state().p_m;
            r.min_pm_rpm = s.rpm;
        }
        r.min_area = std::min(r.min_area, s.signal("ecu.idle_area"));
        if (k > 500 && sim.state().ignition != 0) r.lowest_rpm = std::min(r.lowest_rpm, s.rpm);
        if (std::fabs(s.rpm - 950) > 50) last_out = static_cast<double>(k + 1) * sim.dt();
    }
    r.end_rpm = sim.snapshot().rpm;
    r.back_within = last_out;
    (void)A_min;
    return r;
}

TEST("D7 / F-1 regression (rev 7): overrun and ignition off, and D1-D3: no fault, p_m >= 5 kPa, A_idle >= A_min") {
    Sim ref;
    load_bnr34(ref);
    const double A_min = ref.mv_config().ecu.A_min;
    auto t = [&](double s) { return ref.ticks_for(s); };
    const std::vector<InputCommand> d7 = {{t(0.5), Channel::DynoMode, 2},           {t(0.5), Channel::DynoSetpoint, 3000},
                                          {t(0.5), Channel::AcceleratorAnalog, 0.6}, {t(2.5), Channel::AcceleratorAnalog, 0},
                                          {t(3.0), Channel::DynoMode, 0}};
    auto with_off = d7;
    with_off.push_back({t(4.0), Channel::Ignition, 0});
    const OverrunCase cases[] = {
        {"D7 (F1, ignition off 4 s)", with_off, 12.0, true},
        {"D7 without ignition off", d7, 12.0, false},
        {"D1 tap 0.1 s at 0.5 s", {{t(0.5), Channel::AcceleratorAnalog, 1}, {t(0.6), Channel::AcceleratorAnalog, 0}}, 8.0, false},
        {"D2 0.3 for 2 s at 0.5 s", {{t(0.5), Channel::AcceleratorAnalog, 0.3}, {t(2.5), Channel::AcceleratorAnalog, 0}}, 10.0, false},
        {"D3 WOT 0.5-3.5 s", {{t(0.5), Channel::AcceleratorAnalog, 1}, {t(3.5), Channel::AcceleratorAnalog, 0}}, 10.0, false},
        {"D3 then ignition off 4 s",
         {{t(0.5), Channel::AcceleratorAnalog, 1}, {t(3.5), Channel::AcceleratorAnalog, 0}, {t(4.0), Channel::Ignition, 0}}, 12.0, true},
        {"D5 ignition off at ~3000 rpm",
         {{0, Channel::AcceleratorAnalog, 0.3}, {t(1.0), Channel::AcceleratorAnalog, 0}, {t(1.0), Channel::Ignition, 0}}, 8.0, true},
        {"ignition off at idle", {{t(0.5), Channel::Ignition, 0}}, 6.0, true},
    };
    for (const auto& c : cases) {
        const auto r = run_case(c, A_min);
        std::printf("  %-30s fault %s, min p_m %6.2f kPa at %5.0f rpm, min A_idle %.3e, lowest %4.0f rpm, end %6.1f rpm, back "
                    "within 950+-50 from %.3f s\n",
                    c.name, r.fault ? "YES" : "no", r.min_pm / 1000, r.min_pm_rpm, r.min_area, c.ign_off ? 0.0 : r.lowest_rpm,
                    r.end_rpm, c.ign_off ? 0.0 : r.back_within);
        CHECK_MSG(!r.fault && r.min_pm >= 5000.0 && r.min_area >= A_min, "%s", c.name);
        if (c.ign_off) CHECK_MSG(r.end_rpm == 0.0, "%s: omega reaches 0", c.name);
        else CHECK_MSG(std::fabs(r.end_rpm - 950) <= 50 && r.back_within >= 0, "%s: back to idle", c.name);
    }
}

TEST("I1a constraint: IN-TAP-HOLD on the test package still ends at the I1a layout-1 H 9cab9245ef3e0332") {
    Sim sim;
    vss_test::load_fixture(sim);
    vss_test::submit_tap_hold(sim);
    sim.advance(sim.ticks_for(10.0));
    std::printf("  final H %s (layout %d)\n", hex64(sim.state_hash()).c_str(), sim.hash_layout());
    CHECK(hex64(sim.state_hash()) == "9cab9245ef3e0332" && sim.hash_layout() == 1);
}

VSS_TEST_MAIN
