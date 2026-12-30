// Time control (contract C2.7 §3.1, ADR-001 §5.4): real-time accumulator with an injectable clock, playback rate,
// pause, theta* angle stepping with tick minimality, advance_until_angle, stopped-crank, not-reached and faulted
// rules (a faulted Sim runs no tick; the status is "faulted" with the not-reached bookkeeping, ADR-001 §5.1).
// Nothing here is part of the state hash.
#pragma once
#include <cstdint>
#include <string>

#include "vss/sim.hpp"

namespace vss {

class Clock {
public:
    virtual ~Clock() = default;
    virtual double now() = 0;  // seconds, monotonic
};

// Synthetic clock for tests (hook 9): advanced explicitly.
class ManualClock : public Clock {
public:
    double now() override { return t_; }
    void advance(double dt) { t_ += dt; }
    void set(double t) { t_ = t; }

private:
    double t_ = 0.0;
};

class SteadyClock : public Clock {
public:
    double now() override;
};

enum class StepStatus { Ok, CrankStopped, NotReached, NotPaused, InvalidArgument, Faulted };
const char* step_status_name(StepStatus s);

struct StepResult {
    StepStatus status = StepStatus::Ok;
    std::int64_t ticks_run = 0;
    std::int64_t k_end = 0;        // sim.tick after the call (ticks completed)
    UnwrappedAngle theta_core;     // core theta after the call
    UnwrappedAngle theta_star;     // display target after the call
    UnwrappedAngle theta_star_base;  // C2.8 hook 3: step bookkeeping after the call
    std::int64_t n = 0;
    double delta = 0.0;            // current step size (rad); meaningful when has_delta
    bool has_delta = false;
};

inline constexpr int kMaxTicksPerFrame = 250;
inline constexpr double kStepLimitSeconds = 10.0;  // N(10 s) ticks at most per step or advance_until_angle

class TimeControl {
public:
    TimeControl(Sim& sim, Clock& clock);

    // Called once per rendered frame: reads the clock, accumulates real_dt * rate, runs whole ticks
    // (at most kMaxTicksPerFrame; the excess is dropped and behind_realtime raised). Returns ticks run.
    int frame();

    void pause();
    void resume();
    bool paused() const { return paused_; }
    // Allowed rates: 1, 1/4, 1/10, 1/100, 1/1000. Returns false (unchanged) for anything else.
    bool set_rate(double rate);
    double rate() const { return rate_; }
    bool behind_realtime() const { return behind_; }
    // frame() never runs a tick once sim.tick() == stop_tick (-1: no limit). Used to end a replay at end_tick.
    void set_stop_tick(std::int64_t k) { stop_tick_ = k; }
    double alpha() const;  // interpolation factor acc / dt in [0, 1)

    // Angle stepping while paused (C2.7 §3.1).
    StepResult step_angle(double delta_rad);
    // Runs the minimum number of whole ticks so that theta_core >= target (paused or not).
    // While paused and ok: theta* := target, theta*_base := theta*, n := 0 (C2.9a); not reached: theta* = base = core
    // theta, n = 0; crank stopped: nothing changes. The step size is kept in every case.
    StepResult advance_until_angle(const UnwrappedAngle& target);
    // Headless advance of n whole ticks through time control; while paused theta* := core theta afterwards,
    // theta*_base := theta*, n := 0, step size kept (C2.9). Front-ends advance through this, not Sim::advance.
    // Status (hook 3, R11 L-2): "faulted" if the Sim is faulted before the call (0 ticks) or faults during it (the
    // ticks accepted before the fault), else "ok"; n <= 0 runs nothing.
    StepResult advance(std::int64_t n);

    bool theta_star_active() const { return star_active_; }
    UnwrappedAngle theta_star() const { return star_; }
    UnwrappedAngle theta_star_base() const { return star_base_; }
    std::int64_t step_count() const { return n_; }
    double step_size() const { return delta_; }
    bool has_step_size() const { return has_delta_; }

    // Fills the four core.timectl signals (sim.rate, sim.paused, sim.theta_star, sim.behind_realtime) of a snapshot
    // taken from this TimeControl's Sim (ADR-001 §4, C2.17). sim.rate is the selected rate, also while paused.
    void fill_signals(Snapshot& s) const;
    Snapshot snapshot() const;  // sim.snapshot() + fill_signals

    // Display angle: theta* while paused, otherwise Hermite interpolation between the last two tick states at alpha.
    UnwrappedAngle display_theta() const;

private:
    StepResult result(StepStatus st, std::int64_t ticks) const;
    StepResult faulted(std::int64_t ticks);
    std::int64_t limit_ticks() const;

    Sim& sim_;
    Clock& clock_;
    double last_ = 0.0;
    double acc_ = 0.0;
    double rate_ = 1.0;
    bool paused_ = false;
    bool behind_ = false;
    std::int64_t stop_tick_ = -1;
    bool star_active_ = false;
    UnwrappedAngle star_, star_base_;
    std::int64_t n_ = 0;
    double delta_ = 0.0;
    bool has_delta_ = false;
};

}  // namespace vss
