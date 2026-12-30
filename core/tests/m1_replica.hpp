// R11b (M-1 tests): a guard-free replica of one production tick, used only to find and certify states whose RK4
// stages cross the overspeed limit while every substep end and the tick end stay below it. It repeats the
// production arithmetic (ECU and dyno ZOH, then rk4_crank_tick on the same RHS) and records the largest stage omega
// and the largest substep-end omega. The tests check that it reproduces the production tick bit for bit on a
// non-faulting tick before relying on it.
#pragma once
#include <algorithm>
#include <array>
#include <vector>

#include "vss/mv_model.hpp"
#include "vss/rk4_crank.hpp"

namespace vss_test {

struct ReplicaTick {
    double stage_max = -1, end_max = -1;  // largest stage omega, largest substep-end omega (rad/s)
    double omega_end = 0;                 // tick-end omega
};

// Mean-value path: what mv_tick computes, without any guard.
inline ReplicaTick mv_replica(const vss::MvConfig& c, vss::MvFullState s, double alpha, vss::Ignition ign, double dt,
                              int n_sub, const vss::MvSwitches& sw) {
    using namespace vss;
    ReplicaTick r;
    const double rpm0 = s.omega * 60.0 / kTwoPi;
    const EcuOut eo = ecu_tick(c.ecu, s.ecu, alpha, ign, s.dyno.mode, rpm0, dt, sw.ecu);
    MvInputs u;
    u.alpha = alpha;
    u.A_idle = eo.A_idle;
    u.fuel_cut = eo.fuel_cut;
    u.T_load = dyno_tick(s.dyno, s.omega, dt, sw.dyno);
    u.ignition = ign;
    std::array<double, 3> x{s.omega, s.p_m, s.p_b};
    std::vector<EventRecord> ev;
    rk4_crank_tick<3>(
        x, s.theta,
        [&](const std::array<double, 3>& y, std::array<double, 3>& d, double) {
            r.stage_max = std::max(r.stage_max, y[0]);
            const MvEval e = mv_rhs(c.mv, MvState{y[0], y[1], y[2]}, u);
            d = {e.domega, e.dp_m, e.dp_b};
            return true;
        },
        [](double) {},
        [&](const std::array<double, 3>& y) {
            r.end_max = std::max(r.end_max, y[0]);
            return true;
        },
        dt, n_sub, nullptr, 0, ev);
    r.omega_end = x[0];
    return r;
}

// Prescribed path (Sim, ice.prescribed_speed@0): domega = (target - omega) / tau, without any guard.
inline ReplicaTick prescribed_replica(double omega0, double target, double tau, double dt, int n_sub) {
    using namespace vss;
    ReplicaTick r;
    std::array<double, 1> x{omega0};
    UnwrappedAngle th;
    std::vector<EventRecord> ev;
    rk4_crank_tick<1>(
        x, th,
        [&](const std::array<double, 1>& y, std::array<double, 1>& d, double) {
            r.stage_max = std::max(r.stage_max, y[0]);
            d[0] = (target - y[0]) / tau;
            return true;
        },
        [](double) {},
        [&](const std::array<double, 1>& y) {
            r.end_max = std::max(r.end_max, y[0]);
            return true;
        },
        dt, n_sub, nullptr, 0, ev);
    r.omega_end = x[0];
    return r;
}

// Largest omega0 in [lo, hi] whose replica substep ends all stay at or below the limit (bisection), then stepped
// down until they are strictly below it. Returns the certified omega0, or -1 if the stages do not cross there.
template <class Rep>
double find_stage_only_crossing(Rep&& rep, double lo, double hi) {
    for (int i = 0; i < 200; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (rep(mid).end_max > vss::kOverspeedOmega) hi = mid;
        else lo = mid;
    }
    for (double step = 1e-12; step < 1e-3; step *= 2) {
        const double w = lo - step;
        const ReplicaTick t = rep(w);
        if (t.end_max < vss::kOverspeedOmega && t.omega_end < vss::kOverspeedOmega && t.stage_max > vss::kOverspeedOmega)
            return w;
        if (t.stage_max <= vss::kOverspeedOmega) break;
    }
    return -1;
}

}  // namespace vss_test
