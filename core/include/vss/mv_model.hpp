// One tick of the BNR34 mean-value engine with its controllers (ice.mean_value@1 + ecu.basic_ice@1 +
// dyno.absorber@1 on core.crank), including the fault guard (ADR-001 rev 7 §5.1; contract C2.15 §7 A1, C2.22).
// Order inside a tick: ECU and dyno update once from the previous tick's end state (ZOH), then n_sub RK4 substeps
// of (omega, p_m, p_b) with the angle and clamp rule of rk4_crank_tick. The guard (nonfinite, overspeed,
// plenum_floor, in that order) runs on every RHS evaluation's state, at every substep end and at the end of the tick.
// On a fault the whole state saved at the start of the tick is restored and no events of the tick are kept.
#pragma once
#include <cstdint>
#include <vector>

#include "vss/controllers.hpp"
#include "vss/events.hpp"
#include "vss/mv_engine.hpp"

namespace vss {

enum class Fault : std::uint8_t { None = 0, Nonfinite = 1, PlenumFloor = 2, Overspeed = 3 };
const char* fault_name(Fault f);

inline constexpr double kOverspeedOmega = kOverspeedRpm * kTwoPi / 60.0;  // 2 pi 9,000 / 60 rad/s
// The state checks of the guard, in report order: nonfinite, overspeed, plenum_floor (p_floor <= 0: not checked).
Fault state_fault(double omega, double p_m, double p_b, double p_floor);

struct MvFullState {
    UnwrappedAngle theta;
    double omega = 0, p_m = 0, p_b = 0;
    EcuState ecu;
    DynoState dyno;
};

// Work over one tick (J), summed with the integrator's RK4 weights (engineering §7 D4).
struct MvWork {
    double ind = 0, fric = 0, pump = 0, load = 0, start = 0, clamp = 0;
};

struct MvTickOut {
    Fault fault = Fault::None;
    EcuOut ecu;
    double T_load = 0;
    MvEval end;  // RHS evaluated at the end-of-tick state (for signals); not used by the integrator
    MvWork work;
    int clamped_substeps = 0;
};

struct MvSwitches {
    EcuSwitches ecu;
    DynoSwitches dyno;
    // Test-only fault injection (contract C2.15 §7 A1): reject the tick whose number equals this, reason inject_fault.
    std::int64_t inject_fault_tick = -1;
    Fault inject_fault = Fault::Nonfinite;
};

struct MvConfig {
    MvParams mv;
    EcuParams ecu;
};

// Advances s by one tick. Events found are appended to `events` only if the tick is accepted.
MvTickOut mv_tick(const MvConfig& c, MvFullState& s, double alpha, Ignition ign, double dt, int n_sub,
                  EventDetector* det, std::int64_t tick, std::vector<EventRecord>& events, const MvSwitches& sw);

}  // namespace vss
