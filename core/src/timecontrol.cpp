#include "vss/timecontrol.hpp"

#include <chrono>
#include <cmath>

namespace vss {

double SteadyClock::now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

const char* step_status_name(StepStatus s) {
    switch (s) {
        case StepStatus::Ok: return "ok";
        case StepStatus::CrankStopped: return "crank stopped";
        case StepStatus::NotReached: return "not reached";
        case StepStatus::NotPaused: return "not paused";
        case StepStatus::InvalidArgument: return "invalid argument";
        case StepStatus::Faulted: return "faulted";
    }
    return "?";
}

TimeControl::TimeControl(Sim& sim, Clock& clock) : sim_(sim), clock_(clock) { last_ = clock_.now(); }

int TimeControl::frame() {
    const double now = clock_.now();
    const double real_dt = now - last_;
    last_ = now;
    if (paused_) return 0;
    acc_ += real_dt * rate_;
    const double dt = sim_.dt();
    int ran = 0;
    behind_ = false;
    while (acc_ >= dt && (stop_tick_ < 0 || sim_.tick() < stop_tick_)) {
        if (ran == kMaxTicksPerFrame) {
            acc_ = std::fmod(acc_, dt);  // excess dropped; ticks are never skipped or enlarged
            behind_ = true;
            break;
        }
        if (sim_.advance(1) == 0) {  // faulted: halt, drop the accumulated time
            acc_ = 0.0;
            break;
        }
        acc_ -= dt;
        ++ran;
    }
    return ran;
}

void TimeControl::pause() {
    if (paused_) return;
    paused_ = true;
    star_ = sim_.state().crank.theta;  // the view snaps to the core state
    star_base_ = star_;                // C2.8: theta*_base := core theta and n := 0 on every pause;
    n_ = 0;                            // the step size persists until a different size is requested
    star_active_ = true;
}

void TimeControl::resume() {
    if (!paused_) return;
    paused_ = false;
    star_active_ = false;  // theta* discarded
    last_ = clock_.now();  // time spent paused is not accumulated
}

bool TimeControl::set_rate(double rate) {
    static const double allowed[] = {1.0, 0.25, 0.1, 0.01, 0.001};
    for (double a : allowed)
        if (rate == a) {
            rate_ = rate;
            return true;
        }
    return false;
}

double TimeControl::alpha() const { return acc_ / sim_.dt(); }

std::int64_t TimeControl::limit_ticks() const { return sim_.ticks_for(kStepLimitSeconds); }

StepResult TimeControl::result(StepStatus st, std::int64_t ticks) const {
    StepResult r;
    r.status = st;
    r.ticks_run = ticks;
    r.k_end = sim_.tick();
    r.theta_core = sim_.state().crank.theta;
    r.theta_star = star_;
    r.theta_star_base = star_base_;
    r.n = n_;
    r.delta = delta_;
    r.has_delta = has_delta_;
    return r;
}

// Faulted: no further tick; bookkeeping as for "not reached" (theta* = base = core theta, n = 0; step size kept).
StepResult TimeControl::faulted(std::int64_t ticks) {
    if (paused_) {
        star_ = sim_.state().crank.theta;
        star_base_ = star_;
        n_ = 0;
    }
    return result(StepStatus::Faulted, ticks);
}

void TimeControl::fill_signals(Snapshot& s) const {
    for (auto& [name, v] : s.signals) {
        if (name == "sim.rate") v = rate_;
        else if (name == "sim.paused") v = paused_ ? 1.0 : 0.0;
        else if (name == "sim.theta_star") v = (paused_ && star_active_ ? star_ : sim_.state().crank.theta).radians();
        else if (name == "sim.behind_realtime") v = behind_ ? 1.0 : 0.0;
    }
}

Snapshot TimeControl::snapshot() const {
    Snapshot s = sim_.snapshot();
    fill_signals(s);
    return s;
}

StepResult TimeControl::step_angle(double delta) {
    if (!paused_) return result(StepStatus::NotPaused, 0);
    if (!(delta > 0.0) || !std::isfinite(delta)) return result(StepStatus::InvalidArgument, 0);
    if (sim_.faulted()) return faulted(0);
    // A refused step leaves theta*, theta*_base, n and the step size unchanged (C2.7 §3.1).
    if (sim_.state().crank.omega <= 0.0) return result(StepStatus::CrankStopped, 0);
    if (!has_delta_ || delta != delta_) {  // new step size: base resets to the current theta*
        star_base_ = star_;
        n_ = 0;
        delta_ = delta;
        has_delta_ = true;
    }
    ++n_;
    star_ = star_base_.plus(static_cast<double>(n_) * delta_);  // closed form, no running sum
    std::int64_t ran = 0;
    const std::int64_t limit = limit_ticks();
    while (sim_.state().crank.theta < star_ && ran < limit) {
        if (sim_.advance(1) == 0) return faulted(ran);
        ++ran;
    }
    if (sim_.state().crank.theta < star_) {
        star_ = sim_.state().crank.theta;  // display never ahead of computed state
        star_base_ = star_;
        n_ = 0;
        return result(StepStatus::NotReached, ran);
    }
    return result(StepStatus::Ok, ran);
}

StepResult TimeControl::advance_until_angle(const UnwrappedAngle& target) {
    if (sim_.faulted()) return faulted(0);
    if (sim_.state().crank.omega <= 0.0) return result(StepStatus::CrankStopped, 0);
    std::int64_t ran = 0;
    const std::int64_t limit = limit_ticks();
    while (sim_.state().crank.theta < target && ran < limit) {
        if (sim_.advance(1) == 0) return faulted(ran);
        ++ran;
    }
    if (sim_.state().crank.theta < target) {
        star_ = sim_.state().crank.theta;
        star_base_ = star_;
        n_ = 0;
        return result(StepStatus::NotReached, ran);
    }
    if (paused_) {  // C2.9 / C2.9a: on ok while paused theta* := target, base := theta*, n := 0, step size kept
        star_ = target;
        star_base_ = star_;
        n_ = 0;
    }
    return result(StepStatus::Ok, ran);
}

StepResult TimeControl::advance(std::int64_t n) {
    if (sim_.faulted()) return faulted(0);
    if (n <= 0) return result(StepStatus::Ok, 0);
    const std::int64_t ran = sim_.advance(n);
    if (sim_.faulted()) return faulted(ran);  // faulted() applies the paused bookkeeping below
    if (paused_) {  // C2.9: theta* := core theta, base := theta*, n := 0, step size kept
        star_ = sim_.state().crank.theta;
        star_base_ = star_;
        n_ = 0;
    }
    return result(StepStatus::Ok, ran);
}

UnwrappedAngle TimeControl::display_theta() const {
    if (paused_ && star_active_) return star_;
    // Cubic Hermite between the start and end of the last tick at alpha (ADR-001 §5.4).
    const CrankState& a = sim_.previous_crank();
    const CrankState& b = sim_.state().crank;
    const double s = alpha(), h = sim_.dt();
    const double d = angle_diff(b.theta, a.theta);
    const double s2 = s * s, s3 = s2 * s;
    const double x = (s3 - 2 * s2 + s) * h * a.omega + (-2 * s3 + 3 * s2) * d + (s3 - s2) * h * b.omega;
    return a.theta.plus(x);
}

}  // namespace vss
