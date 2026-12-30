// Shared helpers for the I1a tests.
#pragma once
#include <stdexcept>
#include <string>
#include <vector>

#include "vss/sim.hpp"

namespace vss_test {

inline std::string pkg(const char* name) { return std::string(VSS_TESTS_DIR) + "/packages/" + name; }

// Loads FX-PRESCRIBED (or FX-PRESCRIBED-STOPPED) and resets to it.
inline void load_fixture(vss::Sim& sim, const char* state = "prescribed", double dt = 0.001) {
    const auto r = sim.load(pkg("prescribed"));
    if (!r.ok) throw std::runtime_error("FX-PRESCRIBED load failed: " + r.errors.front());
    sim.set_dt(dt);
    std::string err;
    if (!sim.reset(state, &err)) throw std::runtime_error("reset failed: " + err);
}

inline void submit(vss::Sim& sim, std::int64_t tick, vss::Channel ch, double v) {
    const std::string e = sim.submit({tick, ch, v});
    if (!e.empty()) throw std::runtime_error("submit refused: " + e);
}

// IN-TAP-HOLD (validation §2) on in.accelerator_analog, as level changes at the given sim times.
inline void submit_tap_hold(vss::Sim& sim) {
    const struct { double t, v; } s[] = {{0.0, 0.0}, {0.5, 1.0}, {0.6, 0.0}, {2.0, 0.3}, {4.0, 0.0}};
    for (const auto& e : s) submit(sim, sim.ticks_for(e.t), vss::Channel::AcceleratorAnalog, e.v);
}

}  // namespace vss_test
