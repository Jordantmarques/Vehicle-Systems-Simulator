// Simulation core (ADR-001 rev 7 §2 core API): package load, reset, input queue, fixed tick, shared crank integrator
// with the package's speed source, angle events, fault guard, state hash, generic snapshots, describe() and
// observers (recorder, CLI trace).
//
// Engine models (selected by the package's crank.speed_source component):
//   - Prescribed (ice.prescribed_speed@0, I1a test package): omega only; hash layout 1.
//   - MeanValue (ice.mean_value@1 + ecu.basic_ice@1 + dyno.absorber@1, BNR34): omega, p_m, p_b; hash layout 2.
//
// Tick numbering: sim.tick = number of ticks completed = index of the next tick to run. A command stamped for tick k
// applies while tick k runs. H(k) is the state hash after tick k, whose hashed "tick" field is k + 1.
//
// Fault guard (ADR-001 §5.1): a rejected tick restores the whole state saved at its start (including the event
// detector), sets sim.fault and halts: no further tick runs until reset() or load_snapshot().
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/controllers.hpp"
#include "vss/crank.hpp"
#include "vss/events.hpp"
#include "vss/hash.hpp"
#include "vss/inputs.hpp"
#include "vss/mv_model.hpp"
#include "vss/package.hpp"

namespace vss {

inline constexpr int kHashLayoutPrescribed = 1;  // contract C2.7 §3.3 (I1a)
inline constexpr int kHashLayoutMeanValue = 2;   // ADR-001 §7.2 layout 2 (I1b, BNR34)
inline constexpr int kDefaultNSub = 8;           // ADR-001 §5.1: n_sub = max(8, ceil(lambda_max dt))

// Test speed source constants (contract C2.7 §5). Unrelated to the engine's declared idle.
inline constexpr double kPrescribedOmegaIdle = 94.25;  // rad/s
inline constexpr double kPrescribedGain = 600.0;       // rad/s per unit pedal
inline constexpr double kPrescribedTau = 0.2;          // s

struct SimState {
    std::int64_t tick = 0;  // ticks completed
    CrankState crank;
    std::int32_t ignition = 2;  // 0 off, 1 start, 2 run
    PedalState pedals;
    std::uint64_t rng = 0;
    // Mean-value engine (layout 2 only)
    double p_m = 0.0, p_b = 0.0;
    EcuState ecu;
    DynoState dyno;
};

struct Snapshot {
    std::int64_t tick = 0;
    double time = 0.0;  // tick * dt
    UnwrappedAngle theta;
    double omega = 0.0;
    double rpm = 0.0;
    double accelerator = 0.0;  // driver.accelerator applied in the last tick
    double key_ramp = 0.0;
    double analog_applied = 0.0;
    std::int32_t ignition = 2;
    std::uint64_t hash = 0;
    int hash_layout = kHashLayoutPrescribed;
    Fault fault = Fault::None;
    // Generic signal set (ADR-001 §4, C2.17): every signal of the package's single-writer table, in table order.
    // sim.rate, sim.paused, sim.theta_star and sim.behind_realtime are filled by TimeControl::fill_signals; Sim
    // gives them their free-running values (rate 1, not paused, theta* = core theta, not behind).
    std::vector<std::pair<std::string, double>> signals;
    std::vector<EventRecord> events;  // events.*: the records of the last tick, in log order
    double signal(const std::string& name) const;  // NaN if absent
};

class TickObserver {
public:
    virtual ~TickObserver() = default;
    virtual void on_commands(std::int64_t /*tick*/, const std::vector<InputCommand>& /*cmds*/) {}
    virtual void on_tick_end(std::int64_t /*tick*/) {}
    // Called when tick `tick` is rejected by the fault guard (its state has been restored; sim.tick() == tick).
    virtual void on_fault(std::int64_t /*tick*/, Fault /*f*/, const std::string& /*reason*/) {}
};

std::string core_build_id();

// Load-time state check (contract C2.26, ADR-001 §3 "State validity at load"). Returns every failed check, in this
// order: any carried value non-finite (NaN, +Inf, -Inf); omega < 0 (clamp invariant); omega > 2 pi 9000/60
// (overspeed); p_m below the plenum floor (mean-value only); then ecu.I_idle outside [A_min - A0, A_max - A0]
// (R3f-L1, mean-value only). A value already refused as non-finite is not tested again by the later checks. Each
// message names the field, the limit and the value (%.17g). guard_invariants = false (hook 18) skips the first four
// checks (fault-guard and clamp invariants) and keeps the I_idle range.
std::vector<std::string> state_check(const SimState& s, EngineModel model, const MvConfig& mv, bool guard_invariants);

class Sim {
public:
    Sim();

    // Loads a package. On failure the previous package (if any) and its state stay loaded.
    LoadResult load(const std::string& package_dir);
    bool loaded() const { return loaded_; }
    const Package& package() const { return pkg_; }
    EngineModel model() const { return pkg_.model; }

    // Resets to a named initial state of the package, or to a state file (snapshot). Clears queue, event log and
    // any fault. Both refuse a state that fails state_check() (C2.26), with every failed check in *error.
    bool reset(const std::string& initial_state_id, std::string* error = nullptr);
    bool load_snapshot(const std::string& state_file, std::string* error = nullptr);
#if VSS_TEST_COMPONENTS
    // Hook 18 (C2.26, ADR-001 §9), test builds only, never shipped: load_snapshot without the fault-guard and clamp
    // invariant checks. Schema, layout and the I_idle range (R3f-L1) still apply.
    bool load_snapshot_unchecked(const std::string& state_file, std::string* error = nullptr);
#endif
    const std::string& initial_state_id() const { return initial_state_id_; }
    std::uint64_t initial_state_hash() const { return initial_hash_; }
    // The current state as a vss.state document (format 0.2.0) that reset()/load_snapshot() accept.
    nlohmann::json state_json(const std::string& id, const std::string& description) const;

    // Queues a command for its tick. Returns an empty string on success, otherwise the refusal reason.
    std::string submit(const InputCommand& c);
    // Runs up to n ticks; stops early on a fault. Returns the ticks run.
    std::int64_t advance(std::int64_t n);

    // Fault guard state (not hashed).
    bool faulted() const { return fault_ != Fault::None; }
    Fault fault() const { return fault_; }
    std::int64_t fault_tick() const { return fault_tick_; }  // index of the rejected tick, -1 if none
    const std::string& fault_reason() const { return fault_reason_; }

    Snapshot snapshot() const;
    std::uint64_t state_hash() const;
    int hash_layout() const { return pkg_.model == EngineModel::MeanValue ? kHashLayoutMeanValue : kHashLayoutPrescribed; }
    // In-memory event ring (default capacity 1,000,000 records); not hashed.
    const EventLog& event_log() const { return events_; }
    // Records with tick in [tick_begin, tick_end); `complete` is false when part of that range was dropped.
    EventRange event_log(std::int64_t tick_begin, std::int64_t tick_end) const { return events_.range(tick_begin, tick_end); }
    void set_event_capacity(std::size_t c) { events_.set_capacity(c); }

    const SimState& state() const { return st_; }
    // State at the start of the last tick (for display interpolation; not hashed, it never affects later state).
    const CrankState& previous_crank() const { return prev_crank_; }
    std::int64_t tick() const { return st_.tick; }
    double dt() const { return dt_; }
    int n_sub() const { return n_sub_override_ > 0 ? n_sub_override_ : n_sub_load_; }
    std::uint64_t seed() const { return seed_; }
    const EngineGeometry& geometry() const { return pkg_.geometry; }
    // Stiffness bound of the loaded package (ADR-001 §5.1): BNR34 from the parameter file; prescribed 1/tau.
    double lambda_max() const { return lambda_max_; }
    const char* lambda_max_basis() const;
    // Engine model configuration and the outputs of the last tick (mean-value packages).
    const MvConfig& mv_config() const { return mv_; }
    const MvTickOut& last_outputs() const { return out_; }

    // Fixed tick length in seconds (CLI --dt, tests). Takes effect immediately for the next tick and for ticks_for();
    // it does not change the state, so call it before reset()/advance(). The load-time n_sub follows dt.
    // Refuses (returns false, unchanged) anything that is not finite and > 0 (R6 L6).
    bool set_dt(double dt);
    // Test builds only (CLI --n-sub, contract C2.7). Returns false in shipped builds.
    bool set_n_sub(int n);
    // "load" (package/ADR value) or "override" (--n-sub), for the replay header (ADR-001 §5.1, R6 L4).
    const char* n_sub_source() const { return n_sub_override_ > 0 && n_sub_override_ != n_sub_load_ ? "override" : "load"; }
    // Test switches in force (hook 12 --freeze-idle-pi, --no-limiter, --freeze-dyno-pi; hook 16
    // --inject-fault=TICK[:nonfinite|plenum_floor|overspeed]). Recorded in the replay header and re-applied on replay.
    // Test builds only: returns false with *error in shipped builds or for an unknown switch.
    bool set_test_switches(std::vector<std::string> s, std::string* error = nullptr);
    const std::vector<std::string>& test_switches() const { return test_switches_; }
    void set_seed(std::uint64_t seed) { seed_ = seed; }
    std::int64_t ticks_for(double seconds) const;  // N(t) = round(t / dt)

    void add_observer(TickObserver* o) { observers_.push_back(o); }
    void remove_observer(TickObserver* o);

    // describe() (ADR-001 §4, C2.17): package, components, signals with writers, n_sub and its source, lambda_max,
    // hash_layout and its fields, test switches, core version and build id.
    nlohmann::json describe() const;

    // Hashed fields in ADR-001 §7.2 order for the package's layout. The visitor is called as v(name, field&) with
    // field of type std::int64_t, double, std::uint8_t, std::int32_t or std::uint64_t.
    template <class V>
    void visit_hashed(V&& v) {
        const bool mv = pkg_.model == EngineModel::MeanValue;
        v("tick", st_.tick);
        v("theta.rev", st_.crank.theta.rev);
        v("theta.frac", st_.crank.theta.frac);
        v("omega", st_.crank.omega);
        if (mv) {
            v("p_m", st_.p_m);
            v("p_b", st_.p_b);
            v("ecu.I_idle", st_.ecu.I_idle);
            v("ecu.limiter_cutting", st_.ecu.cutting);
            v("ecu.fuel_cut", st_.ecu.fuel_cut);
            v("dyno.mode", st_.dyno.mode);
            v("dyno.setpoint", st_.dyno.setpoint);
            v("dyno.integrator", st_.dyno.I);
        }
        v("ignition", st_.ignition);
        if (mv) {
            v("ecu.engine_on", st_.ecu.engine_on);
            v("dyno.ramp", st_.dyno.ramp);
        }
        v("pedals.key_raw", st_.pedals.key_raw);
        v("pedals.key_down", st_.pedals.key_down);
        v("pedals.ramp", st_.pedals.ramp);
        v("pedals.deferred_release", st_.pedals.deferred_release);
        v("pedals.analog_applied", st_.pedals.analog_applied);
        v("pedals.analog_carry", st_.pedals.analog_carry);
        v("pedals.analog_latched", st_.pedals.analog_latched);
        v("pedals.key_latched", st_.pedals.key_latched);
        for (auto& s : det_.slots()) v("events.next", s.next);
        v("rng", st_.rng);
    }
    std::vector<std::string> hashed_field_names() const;
    // Test hook 11: perturbs hashed field i (by visit order) in place.
    void perturb_hashed_field(size_t i);

private:
    bool tick_once();
    bool apply_state_json(const std::string& path, const std::string& id, std::string* error, bool guard_invariants = true);
    void refresh_outputs();  // out_ for the current state (after reset / load_snapshot)
    void update_n_sub();
    void apply_switches_to_state();

    Package pkg_;
    bool loaded_ = false;
    SimState st_;
    CrankState prev_crank_;
    EventDetector det_;
    std::vector<std::int64_t> det_saved_;
    std::map<std::int64_t, std::vector<InputCommand>> queue_;
    EventLog events_;
    std::vector<EventRecord> tick_events_;
    std::vector<TickObserver*> observers_;
    std::string initial_state_id_;
    std::uint64_t initial_hash_ = 0;
    double dt_ = 0.001;
    int n_sub_load_ = kDefaultNSub;
    int n_sub_override_ = -1;
    double lambda_max_ = 0.0;
    std::vector<std::string> test_switches_;
    std::uint64_t seed_ = 0;
    double last_p_ = 0.0;
    bool has_pedals_ = false, has_dyno_ = false;
    double in_last_[5] = {0, 0, 2, 0, 0};  // last value received per in.* channel (signals only, not hashed)
    // Mean-value engine
    MvConfig mv_;
    MvSwitches sw_;
    MvTickOut out_;
    // Fault guard
    Fault fault_ = Fault::None;
    std::int64_t fault_tick_ = -1;
    std::string fault_reason_;
};

}  // namespace vss
