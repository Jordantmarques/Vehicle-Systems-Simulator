// Shared crank integrator, generalised to N coupled states (ADR-001 rev 7 §5.1, §5.2; engineering rev 7 §4.1).
// x[0] is omega. Per substep: classical RK4 on x; delta-theta from the same stages, (h/6)(w1 + 2 w2 + 2 w3 + w4);
// then the per-substep clamp: omega_u < 0 -> omega = 0, delta-theta = 0, clamp energy reported; else delta-theta < 0
// -> 0. Angle events are scanned after each substep. A stage RHS may reject the tick (fault), which stops it, and so
// may the substep-end check end_ok(x) (ADR §5.1 fault guard "in any RHS evaluation or at any substep end"), which
// sees the clamped substep-end state. Neither check changes the arithmetic.
// For N = 1 the arithmetic is the same as crank_rk4_tick (I1a), so I1a layout-1 hashes are unchanged.
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "vss/angle.hpp"
#include "vss/events.hpp"

namespace vss {

// The RHS callback: bool f(const std::array<double,N>& x, std::array<double,N>& dx, double weight)
// fills dx and returns false to reject the tick. `weight` is h * b_s (RK4 weight of the stage within the substep),
// for summing work terms with the integrator's own quadrature (engineering §7 D4).
// on_clamp(omega_u) is called for every substep whose unclamped end speed was negative.
// end_ok(const std::array<double,N>& x) -> bool is called at every substep end; false rejects the tick.
template <std::size_t N, class F, class C, class E>
bool rk4_crank_tick(std::array<double, N>& x, UnwrappedAngle& theta, F&& f, C&& on_clamp, E&& end_ok, double dt,
                    int n_sub, EventDetector* det, std::int64_t tick, std::vector<EventRecord>& events) {
    using V = std::array<double, N>;
    const double h = dt / static_cast<double>(n_sub);
    for (int i = 0; i < n_sub; ++i) {
        const UnwrappedAngle th0 = theta;
        const V x0 = x;
        V k1, k2, k3, k4, xs;
        if (!f(x0, k1, h / 6.0)) return false;
        for (std::size_t j = 0; j < N; ++j) xs[j] = x0[j] + 0.5 * h * k1[j];
        const double w2 = xs[0];
        if (!f(xs, k2, h / 3.0)) return false;
        for (std::size_t j = 0; j < N; ++j) xs[j] = x0[j] + 0.5 * h * k2[j];
        const double w3 = xs[0];
        if (!f(xs, k3, h / 3.0)) return false;
        for (std::size_t j = 0; j < N; ++j) xs[j] = x0[j] + h * k3[j];
        const double w4 = xs[0];
        if (!f(xs, k4, h / 6.0)) return false;
        for (std::size_t j = 0; j < N; ++j) x[j] = x0[j] + h / 6.0 * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]);
        double dtheta = h / 6.0 * (x0[0] + 2.0 * w2 + 2.0 * w3 + w4);
        if (x[0] < 0.0) {
            on_clamp(x[0]);
            x[0] = 0.0;
            dtheta = 0.0;
        } else if (dtheta < 0.0) {
            dtheta = 0.0;
        }
        theta.add(dtheta);
        if (!end_ok(x)) return false;
        if (det) det->scan(th0, x0[0], theta, x[0], h, tick, i, n_sub, events);
    }
    return true;
}

// Without a substep-end check (used by the I1a bit-identity test).
template <std::size_t N, class F, class C>
bool rk4_crank_tick(std::array<double, N>& x, UnwrappedAngle& theta, F&& f, C&& on_clamp, double dt, int n_sub,
                    EventDetector* det, std::int64_t tick, std::vector<EventRecord>& events) {
    return rk4_crank_tick<N>(x, theta, f, on_clamp, [](const std::array<double, N>&) { return true; }, dt, n_sub, det,
                             tick, events);
}

}  // namespace vss
