#include "vss/mv_model.hpp"

#include <array>
#include <cmath>

#include "vss/rk4_crank.hpp"

namespace vss {

const char* fault_name(Fault f) {
    switch (f) {
        case Fault::None: return "none";
        case Fault::Nonfinite: return "nonfinite";
        case Fault::PlenumFloor: return "plenum_floor";
        case Fault::Overspeed: return "overspeed";
    }
    return "?";
}

Fault state_fault(double omega, double p_m, double p_b, double p_floor) {
    if (!std::isfinite(omega) || !std::isfinite(p_m) || !std::isfinite(p_b)) return Fault::Nonfinite;
    if (omega > kOverspeedOmega) return Fault::Overspeed;
    if (p_floor > 0.0 && p_m < p_floor) return Fault::PlenumFloor;
    return Fault::None;
}

MvTickOut mv_tick(const MvConfig& c, MvFullState& s, double alpha, Ignition ign, double dt, int n_sub,
                  EventDetector* det, std::int64_t tick, std::vector<EventRecord>& events, const MvSwitches& sw) {
    const MvFullState saved = s;
    const std::size_t ev0 = events.size();
    MvTickOut out;
    const double rpm0 = s.omega * 60.0 / kTwoPi;

    out.ecu = ecu_tick(c.ecu, s.ecu, alpha, ign, s.dyno.mode, rpm0, dt, sw.ecu);
    out.T_load = dyno_tick(s.dyno, s.omega, dt, sw.dyno);

    MvInputs u;
    u.alpha = alpha;
    u.A_idle = out.ecu.A_idle;
    u.fuel_cut = out.ecu.fuel_cut;
    u.T_load = out.T_load;
    u.ignition = ign;
    // T_load is held for the tick but is 0 whenever omega = 0 (absorb only); stages see the held value.

    Fault fault = Fault::None;
    MvWork& W = out.work;
    auto rhs = [&](const std::array<double, 3>& x, std::array<double, 3>& dx, double weight) {
        fault = state_fault(x[0], x[1], x[2], c.mv.p_floor);  // every RHS evaluation (ADR §5.1, C2.22)
        if (fault != Fault::None) return false;
        const MvEval e = mv_rhs(c.mv, MvState{x[0], x[1], x[2]}, u);
        if (!std::isfinite(e.domega) || !std::isfinite(e.dp_m) || !std::isfinite(e.dp_b)) {
            fault = Fault::Nonfinite;
            return false;
        }
        dx = {e.domega, e.dp_m, e.dp_b};
        const double w = weight * x[0];
        W.ind += w * e.T_ind;
        W.fric += w * e.T_fric;
        W.pump += w * e.T_pump;
        W.load += w * e.T_load;
        W.start += w * e.T_start;
        return true;
    };
    auto on_clamp = [&](double wu) {
        W.clamp += 0.5 * c.mv.J * wu * wu;
        ++out.clamped_substeps;
    };
    std::array<double, 3> x{s.omega, s.p_m, s.p_b};
    auto end_ok = [&](const std::array<double, 3>& y) {  // every substep end
        fault = state_fault(y[0], y[1], y[2], c.mv.p_floor);
        return fault == Fault::None;
    };
    bool ok = rk4_crank_tick<3>(x, s.theta, rhs, on_clamp, end_ok, dt, n_sub, det, tick, events);
    if (ok) {
        s.omega = x[0];
        s.p_m = x[1];
        s.p_b = x[2];
        fault = state_fault(s.omega, s.p_m, s.p_b, c.mv.p_floor);  // end of the tick
        if (tick == sw.inject_fault_tick) fault = sw.inject_fault;
    }
    if (fault != Fault::None) {
        s = saved;
        events.resize(ev0);
        out.fault = fault;
        out.work = MvWork{};
        return out;
    }
    out.end = mv_rhs(c.mv, MvState{s.omega, s.p_m, s.p_b}, u);
    return out;
}

}  // namespace vss
