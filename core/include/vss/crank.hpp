// Shared crank integrator (contract C2.7 §5): classical RK4 substeps inside the fixed tick, unwrapped angle
// integrated per substep from 0 and added at the substep end (ADR-001 §5.1, §5.2), angle events after each substep.
// I1a uses it with the prescribed-speed law; I1b keeps it for the crank states of the engine model.
#pragma once
#include <vector>

#include "vss/angle.hpp"
#include "vss/events.hpp"

namespace vss {

struct CrankState {
    UnwrappedAngle theta;
    double omega = 0.0;
};

// Advances one tick of length dt in n_sub substeps. `domega(omega)` returns d(omega)/dt with all controller
// outputs and inputs held for the tick. Crossings found in each substep are appended to `events` (unsorted).
template <class F>
void crank_rk4_tick(CrankState& s, F&& domega, double dt, int n_sub, EventDetector* det, std::int64_t tick,
                    std::vector<EventRecord>& events) {
    const double h = dt / static_cast<double>(n_sub);
    for (int i = 0; i < n_sub; ++i) {
        const UnwrappedAngle th0 = s.theta;
        const double w0 = s.omega;
        const double k1w = domega(w0), k1t = w0;
        const double w2 = w0 + 0.5 * h * k1w;
        const double k2w = domega(w2), k2t = w2;
        const double w3 = w0 + 0.5 * h * k2w;
        const double k3w = domega(w3), k3t = w3;
        const double w4 = w0 + h * k3w;
        const double k4w = domega(w4), k4t = w4;
        s.omega = w0 + h / 6.0 * (k1w + 2.0 * k2w + 2.0 * k3w + k4w);
        s.theta.add(h / 6.0 * (k1t + 2.0 * k2t + 2.0 * k3t + k4t));
        if (det) det->scan(th0, w0, s.theta, s.omega, h, tick, i, n_sub, events);
    }
}

}  // namespace vss
