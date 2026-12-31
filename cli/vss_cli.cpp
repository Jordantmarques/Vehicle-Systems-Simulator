// vss_cli: headless entry point (ADR-001 §9 seam 1; contract C2.8 §1, §5).
//
//   vss_cli run      --scenario <file.json> --out <dir> [--package <dir>] [--state <id>] [--dt <s>] [--seed <n>] [--event-capacity <n>]
//                    [--hash-every <n>] [--record <file> [--record-hash-every <n>, default 100]] [--n-sub <n>]* [--freeze-idle-pi]* [--no-limiter]* [--freeze-dyno-pi]*
//                    [--inject-fault <tick>[:nonfinite|plenum_floor|overspeed]]* (hook 16)
//                    [--state-file <file> [--load-unchecked]*]  start from a vss.state file instead of --state <id>
//                    (load_snapshot with the C2.26 load-time state check; --load-unchecked = hook 18, which skips the
//                    fault-guard and clamp invariants; not with --record). A refused state file exits 2.
//                    [--save-state <file> --state-id <id> [--state-description <text>]]  final state as a vss.state file
//                    (tick 0, theta.rev mod 2) with <file>.provenance.json (scenario, H, steady check over the last 1 s)
//                    Exit 0 ok, 7 the run was halted by a fault (fault record in run.json and in the recording).
//   vss_cli replay   --package <dir> --replay <file> [--out <dir> [--hash-every <n>]] [--event-capacity <n>]
//                    [--fps <f> | --uncapped | --jitter-ms <min>,<max> [--jitter-seed <s>]] [--rate <r>]
//                    (with --out: trace.csv, hashes.csv, events.jsonl, replay.json; with a frame option the replay
//                    runs through TimeControl on a synthetic clock and stops at end_tick. Exit 0 ok, 3 refused,
//                    4 hash mismatch, 5 no hash checked, 6 stopped early)
//   vss_cli describe --package <dir> [--dt <s>] [--n-sub <n>]*          (also: vss_cli --describe ...)
//   vss_cli bench    --package <dir> [--state <id>] [--ticks <n>]        (also: vss_cli --bench [<n>] ...)
//   vss_cli kin      --package <dir> --deg <theta_deg> [--deg ...]
//   (* test builds only: VSS_TEST_COMPONENTS=ON)
//
// Scenario file (JSON):
//   { "package": "<dir, relative to the scenario file or absolute>", "initial_state": "<id>",
//     "dt": 0.001, "seed": 0, "duration_s": 10 (or "ticks": N),
//     "inputs": [ { "t": <s> | "tick": <k>, "channel": "<channel>", "value": <v> }, ... ],   // submission order
//     "ops": [ ... ] }                                                                       // optional
//   Without "ops" the run advances duration_s (or ticks). Ops, executed in order:
//     {"op":"advance","ticks":n} | {"op":"advance_to","t":s} | {"op":"advance_to","tick":k}
//     {"op":"pause"} | {"op":"resume"} | {"op":"rate","value":r}
//     {"op":"step_angle","deg":d,"repeat":n,"log":"each"|"last"}
//     {"op":"advance_until_angle","deg":abs_deg} | {"op":"advance_until_angle","delta_deg":d}
//     {"op":"submit","channel":c,"value":v,"tick":"next"|k}
//     {"op":"reads","count":n}                  snapshot()/state_hash() reads; reports whether H changed
//     {"op":"frames","hz":60,"seconds":10,"jitter_ms":[5,50],"jitter_seed":1}   synthetic-clock frames (hook 9)
//     {"op":"kin"}                               kinematics at theta* while paused, else at core theta
//     {"op":"snapshot"}
//   Channels: in.key_w, in.accelerator_analog, in.ignition, in.dyno_mode, in.dyno_setpoint, release_all,
//             focus_lost, focus_regained, device_disconnected. Sim time t maps to tick N(t) = round(t / dt).
//   in.dyno_mode: 0 none, 1 constant_torque, 2 constant_speed, 3 fan. in.dyno_setpoint: N m, rpm, or T_ref in N m at
//   4,400 rpm (fan). Commands apply in submission order and a mode entry resets the setpoint to the mode default
//   (contract C2.18), so send dyno_mode before dyno_setpoint in a tick; the CLI warns otherwise.
//
// Outputs in --out: run.json (run record), trace.csv (one row per tick), events.jsonl, hashes.csv, ops.jsonl.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/kinematics.hpp"
#include "vss/replay.hpp"
#include "vss/sim.hpp"
#include "vss/timecontrol.hpp"

using namespace vss;
using nlohmann::json;
namespace fs = std::filesystem;

namespace {

struct Args {
    std::string mode;
    std::map<std::string, std::vector<std::string>> opt;
    std::vector<std::string> flags;
    std::string cmdline;
    std::string cmdline_portable;  // "vss_cli <args>": no executable path (committed provenance files)
    bool has(const std::string& k) const { return opt.count(k) || std::find(flags.begin(), flags.end(), k) != flags.end(); }
    std::string get(const std::string& k, const std::string& d = "") const {
        auto it = opt.find(k);
        return it == opt.end() || it->second.empty() ? d : it->second.back();
    }
};

const char* kValueOpts[] = {"--scenario", "--out", "--package", "--state", "--dt", "--seed", "--hash-every", "--record",
                            "--n-sub", "--replay", "--ticks", "--deg", "--event-capacity", "--fps", "--rate",
                            "--jitter-ms", "--jitter-seed", "--record-hash-every", "--inject-fault", "--save-state",
                            "--state-id", "--state-description", "--state-file"};

bool takes_value(const std::string& a) {
    for (auto* v : kValueOpts)
        if (a == v) return true;
    return false;
}

Args parse(int argc, char** argv) {
    Args a;
    for (int i = 0; i < argc; ++i) a.cmdline += (i ? " " : "") + std::string(argv[i]);
    a.cmdline_portable = "vss_cli";
    for (int i = 1; i < argc; ++i) a.cmdline_portable += " " + std::string(argv[i]);
    for (int i = 1; i < argc; ++i) {
        std::string s = argv[i];
        if (i == 1 && s.rfind("--", 0) != 0) {
            a.mode = s;
            continue;
        }
        if (s == "--describe" || s == "--bench") {
            a.mode = s.substr(2);
            if (s == "--bench" && i + 1 < argc && argv[i + 1][0] != '-') a.opt["--ticks"].push_back(argv[++i]);
            continue;
        }
        if (takes_value(s)) {
            if (i + 1 >= argc) throw std::runtime_error("missing value for " + s);
            a.opt[s].push_back(argv[++i]);
        } else {
            a.flags.push_back(s);
        }
    }
    return a;
}

std::string num(double v) {
    std::ostringstream s;
    s.precision(17);
    s << v;
    return s.str();
}

int fail(const std::string& msg) {
    std::fprintf(stderr, "vss_cli: %s\n", msg.c_str());
    return 2;
}

bool load_sim(Sim& sim, const std::string& pkg, std::string& err) {
    const auto r = sim.load(pkg);
    if (!r.ok) {
        err = "package refused:";
        for (const auto& e : r.errors) err += "\n  " + e;
        return false;
    }
    return true;
}

// Test-only switches (hook 12 and hook 16, C2.8 §3.1, C2.15 §7 A1). Recorded in the replay header.
bool apply_test_flags(const Args& a, Sim& sim, json& rec, std::string& err) {
    json t = json::object();
    std::vector<std::string> names;  // switches in force, for the replay header (--n-sub is n_sub_source)
    const bool mv = sim.model() == EngineModel::MeanValue;
    for (const char* f : {"--freeze-idle-pi", "--no-limiter", "--freeze-dyno-pi"}) {
        if (!a.has(f)) continue;
        if (!VSS_TEST_COMPONENTS) {
            err = std::string(f) + " is available only in test builds (VSS_TEST_COMPONENTS=ON)";
            return false;
        }
        t[f] = mv ? "in force" : "accepted; no-op: this package has no such controller";
        names.push_back(f);
    }
    if (a.has("--inject-fault")) {
        if (!VSS_TEST_COMPONENTS) {
            err = "--inject-fault is available only in test builds (VSS_TEST_COMPONENTS=ON)";
            return false;
        }
        names.push_back("--inject-fault=" + a.get("--inject-fault"));
        t["--inject-fault"] = a.get("--inject-fault");
    }
    if (!sim.set_test_switches(names, &err)) return false;
    if (a.has("--n-sub")) {
        const int n = std::stoi(a.get("--n-sub"));
        if (!sim.set_n_sub(n)) {
            err = VSS_TEST_COMPONENTS ? "--n-sub must be >= 1" : "--n-sub is available only in test builds (VSS_TEST_COMPONENTS=ON)";
            return false;
        }
        t["--n-sub"] = n;
    }
    rec["test_switches"] = t;
    return true;
}

bool apply_dt(Sim& sim, double dt, std::string& err) {
    if (sim.set_dt(dt)) return true;
    err = "dt must be finite and > 0 (got " + std::to_string(dt) + ")";
    return false;
}

json angle_json(const UnwrappedAngle& a) { return {{"rev", a.rev}, {"frac", a.frac}, {"deg", a.degrees()}}; }

json kin_json(const EngineGeometry& g, const UnwrappedAngle& th) {
    const auto k = kinematics(g, th);
    json cyl = json::array();
    for (const auto& c : k.cylinders)
        cyl.push_back({{"cyl", c.cyl},
                       {"cycle_angle_deg", c.cycle_angle_rad / kDeg},
                       {"piston_s_m", c.piston_s_m},
                       {"rod_angle_deg", c.rod_angle_rad / kDeg},
                       {"intake_lift_m", c.intake_lift_m},
                       {"exhaust_lift_m", c.exhaust_lift_m},
                       {"stroke", stroke_name(c.stroke)}});
    return {{"theta", angle_json(th)}, {"intake_cam", angle_json(k.intake_cam)}, {"exhaust_cam", angle_json(k.exhaust_cam)},
            {"cylinders", cyl}};
}

json step_json(const StepResult& r) {
    json j = {{"status", step_status_name(r.status)}, {"ticks_run", r.ticks_run}, {"k_end", r.k_end},
              {"theta_core", angle_json(r.theta_core)}, {"theta_star", angle_json(r.theta_star)},
              {"theta_star_base", angle_json(r.theta_star_base)}, {"n", r.n}};
    if (r.has_delta) j["delta_deg"] = r.delta / kDeg;
    else j["delta_deg"] = nullptr;
    return j;
}

class TraceWriter : public TickObserver {
public:
    TraceWriter(Sim& sim, const fs::path& dir, int hash_every)
        : sim_(sim), hash_every_(hash_every), mv_(sim.model() == EngineModel::MeanValue) {
        trace_.open(dir / "trace.csv", std::ios::binary);
        hashes_.open(dir / "hashes.csv", std::ios::binary);
        events_.open(dir / "events.jsonl", std::ios::binary);
        // The first 14 columns are the I1a trace (unchanged for layout-1 packages); mean-value packages add the
        // engine, controller and work columns after them.
        trace_ << "tick,t_end_s,p,key_ramp,analog_applied,ignition,omega_rad_s,rpm,theta_rev,theta_frac,theta_deg,"
                  "cycle_phase_deg,hash,hash_layout";
        if (mv_)
            trace_ << ",p_m_Pa,p_b_Pa,mdot_air_kg_s,T_ind_Nm,T_fric_Nm,T_pump_Nm,T_start_Nm,T_brake_Nm,P_brake_W,T_load_Nm,"
                      "A_idle_m2,I_idle_m2,fuel_cut,limiter_active,idle_active,engine_on,dyno_mode,dyno_setpoint_SI,"
                      "dyno_I_Nm,dyno_ramp,W_ind_J,W_fric_J,W_pump_J,W_load_J,W_start_J,W_clamp_J,clamped_substeps";
        trace_ << '\n';
        hashes_ << "tick,hash,hash_layout\n";
    }
    void on_tick_end(std::int64_t k) override {
        const Snapshot s = sim_.snapshot();
        const bool h = (k + 1) % hash_every_ == 0;
        trace_ << k << ',' << num(s.time) << ',' << num(s.accelerator) << ',' << num(s.key_ramp) << ',' << num(s.analog_applied)
               << ',' << s.ignition << ',' << num(s.omega) << ',' << num(s.rpm) << ',' << s.theta.rev << ','
               << num(s.theta.frac) << ',' << num(s.theta.degrees()) << ',' << num(s.theta.cycle_phase() / kDeg) << ','
               << (h ? hex64(s.hash) : "") << ',' << (h ? std::to_string(s.hash_layout) : "");
        if (mv_) {
            const auto& st = sim_.state();
            const auto& o = sim_.last_outputs();
            const auto& e = o.end;
            const double tb = e.T_ind - e.T_fric - e.T_pump;
            trace_ << ',' << num(st.p_m) << ',' << num(st.p_b) << ',' << num(e.mdot_cyl) << ',' << num(e.T_ind) << ','
                   << num(e.T_fric) << ',' << num(e.T_pump) << ',' << num(e.T_start) << ',' << num(tb) << ','
                   << num(tb * st.crank.omega) << ',' << num(o.T_load) << ',' << num(o.ecu.A_idle) << ',' << num(st.ecu.I_idle)
                   << ',' << int(st.ecu.fuel_cut) << ',' << int(o.ecu.limiter_active) << ',' << int(o.ecu.idle_active) << ','
                   << int(st.ecu.engine_on) << ',' << int(st.dyno.mode) << ',' << num(st.dyno.setpoint) << ','
                   << num(st.dyno.I) << ',' << num(st.dyno.ramp) << ',' << num(o.work.ind) << ',' << num(o.work.fric) << ','
                   << num(o.work.pump) << ',' << num(o.work.load) << ',' << num(o.work.start) << ',' << num(o.work.clamp)
                   << ',' << o.clamped_substeps;
        }
        trace_ << '\n';
        if (h) hashes_ << k << ',' << hex64(s.hash) << ',' << s.hash_layout << '\n';
        const auto& log = sim_.event_log();
        // Streams every record by sequence number after each tick, so the file holds the full log even when the
        // in-memory ring drops old records. Records dropped before they could be written are counted (ring smaller
        // than one tick's events).
        if (written_ < log.dropped()) {
            lost_ += log.dropped() - written_;
            written_ = log.dropped();
        }
        for (; written_ < log.total(); ++written_) {
            const auto& e = *log.at_seq(written_);
            events_ << json{{"seq", written_}, {"tick", e.tick}, {"frac", e.tick_frac}, {"cyl", e.cyl},
                            {"kind", event_kind_name(e.kind)}, {"angle_rev", e.angle.rev}, {"angle_frac", e.angle.frac},
                            {"angle_deg", e.angle.degrees()}}
                           .dump()
                    << '\n';
        }
    }
    std::uint64_t written() const { return written_; }
    std::uint64_t lost() const { return lost_; }

private:
    Sim& sim_;
    int hash_every_;
    bool mv_;
    std::uint64_t written_ = 0, lost_ = 0;
    std::ofstream trace_, hashes_, events_;
};

json package_json(const Sim& sim) {
    const auto& p = sim.package();
    json comps = json::array();
    for (const auto& c : p.components) comps.push_back({{"id", c.id}, {"type", c.type}});
    json states = json::array();
    for (const auto& [id, path] : p.initial_states) states.push_back(id);
    return {{"id", p.id}, {"version", p.version}, {"hash", p.hash}, {"dir", p.dir}, {"parameters", p.params_path},
            {"parameters_revision", p.params.revision()}, {"components", comps}, {"initial_states", states}};
}

json base_record(const Args& a, const Sim& sim) {
    return {{"core_build_id", core_build_id()},
            {"test_components", VSS_TEST_COMPONENTS ? "ON" : "OFF"},
            {"command_line", a.cmdline},
            {"package", package_json(sim)},
            {"dt", sim.dt()},
            {"n_sub", sim.n_sub()},
            {"n_sub_source", sim.n_sub_source()},
            {"lambda_max", sim.lambda_max()},
            {"core_version", core_version()},
            {"N_of_t", "round(t / dt)"},
            {"hash_layout", sim.hash_layout()},
            {"seed", sim.seed()}};
}

// Records the rpm and p_m ranges over the last `window` ticks (validation's steady criterion for idle_warm: 5 rpm,
// 0.1 kPa over the last second; validation owns the criterion, the CLI only reports the measured ranges).
class SteadyWatcher : public TickObserver {
public:
    SteadyWatcher(Sim& sim, std::int64_t window) : sim_(sim), window_(window) {}
    void on_tick_end(std::int64_t) override {
        rpm_.push_back(sim_.snapshot().rpm);
        pm_.push_back(sim_.state().p_m);
        if (static_cast<std::int64_t>(rpm_.size()) > window_) {
            rpm_.erase(rpm_.begin());
            pm_.erase(pm_.begin());
        }
    }
    json report() const {
        if (rpm_.empty()) return json::object();
        const auto [r0, r1] = std::minmax_element(rpm_.begin(), rpm_.end());
        const auto [p0, p1] = std::minmax_element(pm_.begin(), pm_.end());
        return {{"window_ticks", rpm_.size()},
                {"rpm_min", *r0}, {"rpm_max", *r1}, {"rpm_range", *r1 - *r0},
                {"p_m_min_Pa", *p0}, {"p_m_max_Pa", *p1}, {"p_m_range_Pa", *p1 - *p0},
                {"rpm_end", rpm_.back()}, {"p_m_end_Pa", pm_.back()}, {"p_b_end_Pa", sim_.state().p_b}};
    }

private:
    Sim& sim_;
    std::int64_t window_;
    std::vector<double> rpm_, pm_;
};

json snapshot_json(const Snapshot& s) {
    json sig = json::object();
    for (const auto& [n, v] : s.signals) sig[n] = std::isfinite(v) ? json(v) : json(nullptr);
    return {{"tick", s.tick}, {"time", s.time}, {"theta", angle_json(s.theta)}, {"omega", s.omega}, {"rpm", s.rpm},
            {"p", s.accelerator}, {"hash", hex64(s.hash)}, {"hash_layout", s.hash_layout}, {"fault", fault_name(s.fault)},
            {"signals", sig}, {"events_last_tick", s.events.size()}};
}

std::int64_t tick_of(const json& j, const Sim& sim) {
    if (j.contains("tick")) return j["tick"].get<std::int64_t>();
    return sim.ticks_for(j.at("t").get<double>());
}

int cmd_run(const Args& a) {
    const std::string scen_path = a.get("--scenario");
    const std::string out = a.get("--out");
    if (scen_path.empty() || out.empty()) return fail("run needs --scenario <file> and --out <dir>");
    std::ifstream in(scen_path, std::ios::binary);
    if (!in) return fail("scenario not found: " + scen_path);
    json sc;
    try {
        sc = json::parse(in);
    } catch (const std::exception& e) {
        return fail(std::string("scenario is not valid JSON: ") + e.what());
    }
    std::string pkg = a.get("--package");
    if (pkg.empty()) {
        if (!sc.contains("package")) return fail("no package given (--package or scenario \"package\")");
        fs::path p = sc["package"].get<std::string>();
        if (p.is_relative()) p = fs::path(scen_path).parent_path() / p;
        pkg = p.string();
    }
    Sim sim;
    std::string err;
    if (!load_sim(sim, pkg, err)) return fail(err);
    if (!apply_dt(sim, a.has("--dt") ? std::stod(a.get("--dt")) : sc.value("dt", 0.001), err)) return fail(err);
    sim.set_seed(a.has("--seed") ? std::stoull(a.get("--seed")) : sc.value("seed", std::uint64_t{0}));
    json rec;
    if (!apply_test_flags(a, sim, rec, err)) return fail(err);
    const std::string state = a.get("--state", sc.value("initial_state", ""));
    if (a.has("--event-capacity")) sim.set_event_capacity(std::stoull(a.get("--event-capacity")));
    if (a.has("--load-unchecked") && !VSS_TEST_COMPONENTS)
        return fail("--load-unchecked is available only in test builds (VSS_TEST_COMPONENTS=ON)");
    if (a.has("--load-unchecked") && !a.has("--state-file")) return fail("--load-unchecked needs --state-file <file>");
    if (a.has("--state-file")) {
        // A recording must start from a package initial state (replay resets to initial_state_id).
        if (a.has("--record")) return fail("--state-file cannot be combined with --record");
        if (a.has("--state")) return fail("--state-file and --state are exclusive");
        const std::string sf = a.get("--state-file");
        bool ok = false;
#if VSS_TEST_COMPONENTS
        if (a.has("--load-unchecked")) ok = sim.load_snapshot_unchecked(sf, &err);  // hook 18 (C2.26)
        else
#endif
            ok = sim.load_snapshot(sf, &err);
        if (!ok) return fail(err);
    } else if (!sim.reset(state, &err)) {
        return fail(err);
    }

    fs::create_directories(out);
    const int hash_every = std::stoi(a.get("--hash-every", "100"));
    if (hash_every < 1) return fail("--hash-every must be >= 1");
    const json base = base_record(a, sim);
    for (auto it = base.begin(); it != base.end(); ++it) rec[it.key()] = it.value();
    rec["scenario"] = fs::absolute(scen_path).generic_string();
    rec["initial_state_id"] = sim.initial_state_id();
    rec["initial_state_hash"] = hex64(sim.initial_state_hash());
    rec["hash_every"] = hash_every;

    Recorder recorder;
    const int rec_every = std::stoi(a.get("--record-hash-every", "100"));
    if (rec_every < 1) return fail("--record-hash-every must be >= 1");
    if (a.has("--record") && !recorder.open(sim, a.get("--record"), rec_every, &err)) return fail(err);
    rec["record_hash_every"] = rec_every;
    TraceWriter trace(sim, out, hash_every);
    sim.add_observer(&trace);

    // Inputs: queued in file order (= submission order).
    json warnings = json::array();
    if (sc.contains("inputs")) {
        std::map<std::int64_t, bool> setpoint_seen;  // tick -> a dyno_setpoint was submitted earlier in that tick
        for (const auto& i : sc["inputs"]) {
            InputCommand c;
            if (!parse_channel(i.at("channel").get<std::string>(), c.channel)) return fail("unknown channel " + i["channel"].dump());
            c.tick = tick_of(i, sim);
            c.value = i.value("value", 0.0);
            const std::string r = sim.submit(c);
            if (!r.empty()) return fail("input refused: " + r);
            if (c.channel == Channel::DynoSetpoint) setpoint_seen[c.tick] = true;
            if (c.channel == Channel::DynoMode && setpoint_seen[c.tick]) {
                const std::string w = "tick " + std::to_string(c.tick) +
                                      ": in.dyno_setpoint precedes in.dyno_mode; the mode entry resets it to the mode "
                                      "default (contract C2.18). Send dyno_mode first.";
                warnings.push_back(w);
                std::fprintf(stderr, "vss_cli: warning: %s\n", w.c_str());
            }
        }
    }
    std::unique_ptr<SteadyWatcher> steady;
    if (a.has("--save-state")) {
        if (!a.has("--state-id")) return fail("--save-state needs --state-id <id>");
        steady = std::make_unique<SteadyWatcher>(sim, sim.ticks_for(1.0));
        sim.add_observer(steady.get());
    }

    std::ofstream ops(fs::path(out) / "ops.jsonl", std::ios::binary);
    ManualClock clk;
    TimeControl tc(sim, clk);
    const auto t0 = std::chrono::steady_clock::now();
    if (!sc.contains("ops")) {
        const std::int64_t n = sc.contains("ticks") ? sc["ticks"].get<std::int64_t>() : sim.ticks_for(sc.value("duration_s", 10.0));
        sim.advance(n);
    } else {
        int idx = 0;
        for (const auto& op : sc["ops"]) {
            const std::string name = op.at("op");
            json res = {{"index", idx++}, {"op", name}};
            if (name == "advance") {
                res["result"] = step_json(tc.advance(op.at("ticks").get<std::int64_t>()));
            } else if (name == "advance_to") {
                const auto k = tick_of(op, sim);
                res["result"] = step_json(tc.advance(k > sim.tick() ? k - sim.tick() : 0));
            } else if (name == "pause") {
                tc.pause();
            } else if (name == "resume") {
                tc.resume();
            } else if (name == "rate") {
                res["accepted"] = tc.set_rate(op.at("value").get<double>());
            } else if (name == "step_angle") {
                const int rep = op.value("repeat", 1);
                const bool each = op.value("log", "each") == "each";
                for (int i = 0; i < rep; ++i) {
                    const auto r = tc.step_angle(op.at("deg").get<double>() * kDeg);
                    if (each || i == rep - 1) {
                        json line = res;
                        line["call"] = i;
                        line["result"] = step_json(r);
                        line["hash"] = hex64(sim.state_hash());
                        ops << line.dump() << '\n';
                    }
                }
                continue;
            } else if (name == "advance_until_angle") {
                const UnwrappedAngle target = op.contains("deg") ? UnwrappedAngle::from_radians(op["deg"].get<double>() * kDeg)
                                                                 : sim.state().crank.theta.plus(op.at("delta_deg").get<double>() * kDeg);
                res["target"] = angle_json(target);
                res["result"] = step_json(tc.advance_until_angle(target));
            } else if (name == "submit") {
                InputCommand c;
                if (!parse_channel(op.at("channel").get<std::string>(), c.channel)) return fail("unknown channel in op");
                c.tick = op.contains("tick") && op["tick"].is_number() ? op["tick"].get<std::int64_t>() : sim.tick();
                c.value = op.value("value", 0.0);
                res["refusal"] = sim.submit(c);
                res["stamped_tick"] = c.tick;
            } else if (name == "reads") {
                const auto h = sim.state_hash();
                const auto k = sim.tick();
                bool same = true;
                for (int i = 0; i < op.value("count", 10000); ++i) same = same && sim.snapshot().hash == h && sim.state_hash() == h;
                res["unchanged"] = same && sim.tick() == k;
            } else if (name == "frames") {
                if (op.contains("rate") && !tc.set_rate(op["rate"].get<double>())) return fail("frames: rate not allowed");
                const double hz = op.value("hz", 60.0), secs = op.value("seconds", 1.0);
                std::mt19937_64 rng(op.value("jitter_seed", std::uint64_t{1}));
                const bool jit = op.contains("jitter_ms");
                std::uniform_real_distribution<double> d(jit ? op["jitter_ms"][0].get<double>() / 1000 : 0,
                                                         jit ? op["jitter_ms"][1].get<double>() / 1000 : 0);
                double t = clk.now(), end = t + secs;
                std::int64_t ran = 0, frames = 0;
                bool behind = false;
                while (t < end) {
                    t += jit ? d(rng) : 1.0 / hz;
                    clk.set(t);
                    ran += tc.frame();
                    behind = behind || tc.behind_realtime();
                    ++frames;
                }
                res["frames"] = frames;
                res["ticks_run"] = ran;
                res["behind_realtime_seen"] = behind;
            } else if (name == "kin") {
                const UnwrappedAngle th = tc.paused() && tc.theta_star_active() ? tc.theta_star() : sim.state().crank.theta;
                res["at"] = tc.paused() ? "theta_star" : "theta_core";
                res["kinematics"] = kin_json(sim.geometry(), th);
            } else if (name == "snapshot") {
                res["snapshot"] = snapshot_json(tc.snapshot());
            } else {
                return fail("unknown op '" + name + "'");
            }
            if (tc.paused()) res["paused"] = {{"theta_star", angle_json(tc.theta_star())}, {"theta_star_base", angle_json(tc.theta_star_base())}, {"n", tc.step_count()}, {"theta_core", angle_json(sim.state().crank.theta)}};
            res["tick"] = sim.tick();
            res["hash"] = hex64(sim.state_hash());
            ops << res.dump() << '\n';
        }
    }
    const double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    sim.remove_observer(&trace);
    if (steady) sim.remove_observer(steady.get());
    recorder.close();
    rec["warnings"] = warnings;
    if (sim.faulted())
        rec["fault"] = {{"tick", sim.fault_tick()}, {"fault", fault_name(sim.fault())}, {"reason", sim.fault_reason()}};
    if (steady) {
        // Saved state: the final state with tick 0 and theta.rev mod 2 (same crank and cam phase), so it starts a run
        // like any initial state. Its own hash is recorded next to the generating run's final H (C2.15 §7 B5).
        const std::string sp = a.get("--save-state"), id = a.get("--state-id");
        json st = sim.state_json(id, a.get("--state-description", "generated by vss_cli run --save-state"));
        const std::int64_t rev = st["theta"]["rev"].get<std::int64_t>();
        st["tick"] = 0;
        st["theta"]["rev"] = ((rev % 2) + 2) % 2;
        const std::string text = st.dump(2);  // serialise first: a bad description must not truncate the target
        std::ofstream(sp, std::ios::binary) << text << '\n';
        Sim check;
        std::string e2;
        std::uint64_t saved_hash = 0;
        if (load_sim(check, pkg, e2) && check.load_snapshot(sp, &e2)) saved_hash = check.initial_state_hash();
        else return fail("saved state does not load: " + e2);
        json prov = {{"format", "vss.state_provenance"},
                     {"state", fs::path(sp).filename().generic_string()},
                     {"state_id", id},
                     {"state_hash", hex64(saved_hash)},
                     {"hash_layout", sim.hash_layout()},
                     {"generated_by", {{"command_line", a.cmdline_portable},
                                       {"scenario", fs::path(scen_path).filename().generic_string()},
                                       {"core_version", core_version()},
                                       {"core_build_id", core_build_id()},
                                       {"package_id", sim.package().id},
                                       {"package_hash_at_generation", sim.package().hash},
                                       {"initial_state_id", sim.initial_state_id()},
                                       {"initial_state_hash", hex64(sim.initial_state_hash())},
                                       {"dt", sim.dt()},
                                       {"n_sub", sim.n_sub()},
                                       {"ticks", sim.tick()},
                                       {"final_hash", hex64(sim.state_hash())},
                                       {"final_theta", angle_json(sim.state().crank.theta)}}},
                     {"normalisation", "tick := 0, theta.rev := theta.rev mod 2 (crank and cam phase kept)"},
                     {"steady_last_1s", steady->report()},
                     {"steady_criterion", "validation_engineer's: 5 rpm and 0.1 kPa (ADR-001 §3, C2.15 §7 B5); reported, not judged here"}};
        std::ofstream(sp + ".provenance.json", std::ios::binary) << prov.dump(2) << '\n';
        rec["saved_state"] = {{"file", fs::absolute(sp).generic_string()}, {"state_hash", hex64(saved_hash)},
                              {"steady_last_1s", steady->report()}};
    }
    rec["ticks_completed"] = sim.tick();
    rec["final_hash"] = hex64(sim.state_hash());
    rec["events_logged"] = sim.event_log().total();
    rec["events_written"] = trace.written();
    rec["events_lost_before_write"] = trace.lost();
    rec["event_ring"] = {{"capacity", sim.event_log().capacity()}, {"retained", sim.event_log().size()}, {"dropped", sim.event_log().dropped()}};
    rec["wall_time_s"] = wall;
    if (a.has("--record")) rec["recording"] = fs::absolute(a.get("--record")).generic_string();
    std::ofstream(fs::path(out) / "run.json", std::ios::binary) << rec.dump(2) << '\n';
    std::printf("ran %lld ticks, final H %s (layout %d), %zu events, outputs in %s\n", (long long)sim.tick(),
                hex64(sim.state_hash()).c_str(), sim.hash_layout(), static_cast<size_t>(sim.event_log().total()), out.c_str());
    if (sim.faulted()) {
        std::printf("halted: fault %s at tick %lld (%s)\n", fault_name(sim.fault()), (long long)sim.fault_tick(),
                    sim.fault_reason().c_str());
        return 7;
    }
    return 0;
}

int cmd_replay(const Args& a) {
    Sim sim;
    std::string err;
    if (!load_sim(sim, a.get("--package"), err)) return fail(err);
    if (a.has("--event-capacity")) sim.set_event_capacity(std::stoull(a.get("--event-capacity")));
    const std::string path = a.get("--replay");
    ReplayResult r;
    ReplayFile f;
    json j;
    auto report_refused = [&]() {
        j = base_record(a, sim);
        j["replay"] = path;
        j["refused"] = r.errors;
        j["warnings"] = r.warnings;
        std::cout << j.dump(2) << '\n';
        for (const auto& e : r.errors) std::fprintf(stderr, "vss_cli: replay refused: %s\n", e.c_str());
        return 3;
    };
    if (!read_replay(path, f, &err)) {
        r.errors.push_back(err);
        return report_refused();
    }
    r.errors = prepare_replay(sim, f, &r.warnings);
    if (!r.errors.empty()) return report_refused();
    for (const auto& w : r.warnings) std::fprintf(stderr, "vss_cli: warning: %s\n", w.c_str());

    // Optional outputs (R6 M3): per-tick trace, hashes every --hash-every ticks, full event log.
    std::unique_ptr<TraceWriter> trace;
    if (a.has("--out")) {
        fs::create_directories(a.get("--out"));
        const int he = std::stoi(a.get("--hash-every", "100"));
        if (he < 1) return fail("--hash-every must be >= 1");
        trace = std::make_unique<TraceWriter>(sim, a.get("--out"), he);
        sim.add_observer(trace.get());
    }
    ReplayVerifier v(sim, f);
    sim.add_observer(&v);
    const std::int64_t start = sim.tick();
    // Driver: headless, or TimeControl with a synthetic clock (hook 9): --fps F | --uncapped, --rate R,
    // --jitter-ms a,b [--jitter-seed s]. Frames stop at end_tick exactly.
    json driver = {{"mode", "headless"}};
    std::int64_t frames = 0;
    bool behind = false;
    if (a.has("--fps") || a.has("--uncapped") || a.has("--jitter-ms") || a.has("--rate")) {
        ManualClock clk;
        TimeControl tc(sim, clk);
        const double rate = std::stod(a.get("--rate", "1"));
        if (!tc.set_rate(rate)) return fail("--rate must be one of 1, 0.25, 0.1, 0.01, 0.001");
        const bool want_fault = f.fault_tick >= 0;  // a recorded fault rejected tick end_tick: attempt it
        tc.set_stop_tick(f.end_tick + (want_fault ? 1 : 0));
        double lo = 0, hi = 0;
        const bool jit = a.has("--jitter-ms");
        if (jit) {
            const std::string s = a.get("--jitter-ms");
            const auto c = s.find(',');
            if (c == std::string::npos) return fail("--jitter-ms needs <min>,<max> in milliseconds");
            lo = std::stod(s.substr(0, c)) / 1000;
            hi = std::stod(s.substr(c + 1)) / 1000;
            if (!(lo > 0 && hi >= lo)) return fail("--jitter-ms needs 0 < min <= max");
        }
        const double fps = std::stod(a.get("--fps", "60"));
        if (!jit && !a.has("--uncapped") && !(fps > 0)) return fail("--fps must be > 0");
        const double fixed = a.has("--uncapped") ? 0.0002 : 1.0 / fps;
        const std::uint64_t seed = std::stoull(a.get("--jitter-seed", "1"));
        std::mt19937_64 rng(seed);
        std::uniform_real_distribution<double> d(lo, hi);
        double t = 0;
        const std::int64_t max_frames = 100000000;
        while (sim.tick() < f.end_tick + (want_fault ? 1 : 0) && frames < max_frames && !sim.faulted()) {
            t += jit ? d(rng) : fixed;
            clk.set(t);
            tc.frame();
            behind = behind || tc.behind_realtime();
            ++frames;
        }
        driver = {{"mode", "timecontrol"}, {"rate", rate}, {"frames", frames}, {"behind_realtime_seen", behind}};
        if (jit) driver["jitter_ms"] = {lo * 1000, hi * 1000}, driver["jitter_seed"] = seed;
        else driver[a.has("--uncapped") ? "uncapped_frame_s" : "fps"] = a.has("--uncapped") ? fixed : fps;
    } else {
        sim.advance(f.end_tick - sim.tick() + (f.fault_tick >= 0 ? 1 : 0));
    }
    sim.remove_observer(&v);
    if (trace) sim.remove_observer(trace.get());
    r.check = v.check();
    r.ticks = sim.tick() - start;
    require_hashes(r);
    check_fault(sim, f, r);

    j = base_record(a, sim);
    j["replay"] = path;
    j["driver"] = driver;
    j["warnings"] = r.warnings;
    j["n_sub_source"] = f.header.value("n_sub_source", "load");
    j["ticks"] = r.ticks;
    j["end_tick"] = f.end_tick;
    j["hashes_recorded"] = f.hashes.size();
    j["hashes_checked"] = r.check.hashes_checked;
    j["mismatches"] = r.check.mismatches;
    if (r.check.mismatches) j["first_mismatch"] = r.check.first_mismatch;
    j["final_hash"] = hex64(sim.state_hash());
    j["events_logged"] = sim.event_log().total();
    if (f.fault_tick >= 0) j["recorded_fault"] = {{"tick", f.fault_tick}, {"fault", f.fault}};
    if (sim.faulted()) j["fault"] = {{"tick", sim.fault_tick()}, {"fault", fault_name(sim.fault())}, {"reason", sim.fault_reason()}};
    if (!r.errors.empty()) j["errors"] = r.errors;
    std::cout << j.dump(2) << '\n';
    if (a.has("--out")) std::ofstream(fs::path(a.get("--out")) / "replay.json", std::ios::binary) << j.dump(2) << '\n';
    if (sim.tick() != f.end_tick) {
        std::fprintf(stderr, "vss_cli: replay stopped at tick %lld before end_tick %lld\n", (long long)sim.tick(),
                     (long long)f.end_tick);
        return 6;
    }
    if (r.check.mismatches) return 4;
    if (!r.errors.empty()) {
        for (const auto& e : r.errors) std::fprintf(stderr, "vss_cli: replay failed: %s\n", e.c_str());
        return 5;
    }
    return 0;
}

int cmd_describe(const Args& a) {
    Sim sim;
    std::string err;
    if (!load_sim(sim, a.get("--package"), err)) return fail(err);
    if (a.has("--dt") && !apply_dt(sim, std::stod(a.get("--dt")), err)) return fail(err);
    json rec;
    if (!apply_test_flags(a, sim, rec, err)) return fail(err);
    // Sim::describe() (ADR-001 §4, C2.17) plus the run-record fields of the CLI.
    json j = sim.describe();
    const json base = base_record(a, sim);
    for (auto it = base.begin(); it != base.end(); ++it)
        if (!j.contains(it.key())) j[it.key()] = it.value();
    if (!rec["test_switches"].empty()) j["test_switch_notes"] = rec["test_switches"];
    std::cout << j.dump(2) << '\n';
    return 0;
}

int cmd_bench(const Args& a) {
    Sim sim;
    std::string err;
    if (!load_sim(sim, a.get("--package"), err)) return fail(err);
    std::string state = a.get("--state");
    if (state.empty())
        state = sim.package().initial_states.count("idle_warm") ? "idle_warm" : sim.package().initial_states.begin()->first;
    const std::int64_t n = std::stoll(a.get("--ticks", "1000000"));
    auto run = [&](bool hash_each) {
        if (!sim.reset(state, &err)) throw std::runtime_error(err);
        sim.submit({0, Channel::AcceleratorAnalog, 0.5});
        std::uint64_t sink = 0;
        const auto t0 = std::chrono::steady_clock::now();
        for (std::int64_t i = 0; i < n; ++i) {
            sim.advance(1);
            if (hash_each) sink ^= sim.state_hash();
        }
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        return std::make_pair(s, sink);
    };
    const auto plain = run(false);
    const auto hashed = run(true);
    json j = base_record(a, sim);
    j["bench"] = {{"ticks", n},
                  {"input", "in.accelerator_analog = 0.5 at tick 0"},
                  {"events_logged", sim.event_log().total()}, {"event_ring_retained", sim.event_log().size()},
                  {"seconds", plain.first},
                  {"us_per_tick", plain.first / static_cast<double>(n) * 1e6},
                  {"seconds_with_hash_every_tick", hashed.first},
                  {"us_per_tick_with_hash", hashed.first / static_cast<double>(n) * 1e6},
                  {"sim_seconds", static_cast<double>(n) * sim.dt()}};
    std::cout << j.dump(2) << '\n';
    return 0;
}

int cmd_kin(const Args& a) {
    Sim sim;
    std::string err;
    if (!load_sim(sim, a.get("--package"), err)) return fail(err);
    json out = json::array();
    auto it = a.opt.find("--deg");
    if (it == a.opt.end()) return fail("kin needs --deg <theta_deg>");
    for (const auto& d : it->second) out.push_back(kin_json(sim.geometry(), UnwrappedAngle::from_radians(std::stod(d) * kDeg)));
    std::cout << out.dump(2) << '\n';
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Args a = parse(argc, argv);
        if (a.mode == "run") return cmd_run(a);
        if (a.mode == "replay") return cmd_replay(a);
        if (a.mode == "describe") return cmd_describe(a);
        if (a.mode == "bench") return cmd_bench(a);
        if (a.mode == "kin") return cmd_kin(a);
        std::fprintf(stderr,
                     "usage: vss_cli run|replay|describe|bench|kin [options]  (see the header of cli/vss_cli.cpp)\n%s\n",
                     core_build_id().c_str());
        return a.mode.empty() ? 1 : 2;
    } catch (const std::exception& e) {
        return fail(e.what());
    }
}
