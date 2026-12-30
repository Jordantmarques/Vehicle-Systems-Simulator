// Simulation core (ADR-001 §2 core API) for I1a: package load, reset, input queue, fixed tick, crank integrator with
// the test speed source, angle events, state hash layout 1, snapshots and observers (recorder, CLI trace).
//
// Tick numbering: sim.tick = number of ticks completed = index of the next tick to run. A command stamped for tick k
// applies while tick k runs. H(k) is the state hash after tick k, whose hashed "tick" field is k + 1.
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "vss/crank.hpp"
#include "vss/events.hpp"
#include "vss/hash.hpp"
#include "vss/inputs.hpp"
#include "vss/package.hpp"

namespace vss {

inline constexpr int kHashLayout = 1;  // contract C2.7 §3.3
inline constexpr int kDefaultNSub = 8;  // ADR-001 §1 item 2: n_sub >= 8; no air path in I1a, so lambda_max is n/a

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
    int hash_layout = kHashLayout;
};

class TickObserver {
public:
    virtual ~TickObserver() = default;
    virtual void on_commands(std::int64_t /*tick*/, const std::vector<InputCommand>& /*cmds*/) {}
    virtual void on_tick_end(std::int64_t /*tick*/) {}
};

std::string core_build_id();

class Sim {
public:
    Sim();

    // Loads a package. On failure the previous package (if any) and its state stay loaded.
    LoadResult load(const std::string& package_dir);
    bool loaded() const { return loaded_; }
    const Package& package() const { return pkg_; }

    // Resets to a named initial state of the package, or to a state file (snapshot). Clears queue and event log.
    bool reset(const std::string& initial_state_id, std::string* error = nullptr);
    bool load_snapshot(const std::string& state_file, std::string* error = nullptr);
    const std::string& initial_state_id() const { return initial_state_id_; }
    std::uint64_t initial_state_hash() const { return initial_hash_; }

    // Queues a command for its tick. Returns an empty string on success, otherwise the refusal reason.
    std::string submit(const InputCommand& c);
    void advance(std::int64_t n);

    Snapshot snapshot() const;
    std::uint64_t state_hash() const;
    int hash_layout() const { return kHashLayout; }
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
    int n_sub() const { return n_sub_; }
    std::uint64_t seed() const { return seed_; }
    const EngineGeometry& geometry() const { return pkg_.geometry; }

    // Fixed tick length in seconds (CLI --dt, tests). Takes effect immediately for the next tick and for ticks_for();
    // it does not change the state, so call it before reset()/advance(). Refuses (returns false, unchanged) anything
    // that is not finite and > 0 (R6 L6).
    bool set_dt(double dt);
    // Test builds only (CLI --n-sub, contract C2.7). Returns false in shipped builds.
    bool set_n_sub(int n);
    // "load" (package/ADR value) or "override" (--n-sub), for the replay header (ADR-001 §5.1, R6 L4).
    const char* n_sub_source() const { return n_sub_overridden_ ? "override" : "load"; }
    // Hook 12 flags in force, recorded in the replay header (R6 L4). Test builds only; empty otherwise.
    void set_test_switches(std::vector<std::string> s) { test_switches_ = std::move(s); }
    const std::vector<std::string>& test_switches() const { return test_switches_; }
    void set_seed(std::uint64_t seed) { seed_ = seed; }
    std::int64_t ticks_for(double seconds) const;  // N(t) = round(t / dt)

    void add_observer(TickObserver* o) { observers_.push_back(o); }
    void remove_observer(TickObserver* o);

    // Hashed fields in contract C2.7 §1 order (layout 1). The visitor is called as v(name, field&) with field of type
    // std::int64_t, double, std::uint8_t, std::int32_t or std::uint64_t.
    template <class V>
    void visit_hashed(V&& v) {
        v("tick", st_.tick);
        v("theta.rev", st_.crank.theta.rev);
        v("theta.frac", st_.crank.theta.frac);
        v("omega", st_.crank.omega);
        v("ignition", st_.ignition);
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
    std::vector<std::string> hashed_field_names();
    // Test hook 11: perturbs hashed field i (by visit order) in place.
    void perturb_hashed_field(size_t i);

private:
    void tick_once();
    bool apply_state_json(const std::string& path, const std::string& id, std::string* error);

    Package pkg_;
    bool loaded_ = false;
    SimState st_;
    CrankState prev_crank_;
    EventDetector det_;
    std::map<std::int64_t, std::vector<InputCommand>> queue_;
    EventLog events_;
    std::vector<EventRecord> tick_events_;
    std::vector<TickObserver*> observers_;
    std::string initial_state_id_;
    std::uint64_t initial_hash_ = 0;
    double dt_ = 0.001;
    int n_sub_ = kDefaultNSub;
    bool n_sub_overridden_ = false;
    std::vector<std::string> test_switches_;
    std::uint64_t seed_ = 0;
    double last_p_ = 0.0;
    bool has_pedals_ = false;
};

}  // namespace vss
