// ecu.basic_ice@1 and dyno.absorber@1 (engineering rev 7 §4.3-§4.5; contract C2.15 §7 defaults B1-B4).
// Both run once per tick (zero-order hold) before the substeps and read engine state from the end of the previous
// tick. Their carried state is hashed (ADR-001 §7.2 rows 5-7, 9, 10).
#pragma once
#include <cstdint>

#include "vss/mv_engine.hpp"
#include "vss/params.hpp"

namespace vss {

// ---- ecu.basic_ice@1 ----
struct EcuParams {
    double N_target = 0;       // idle_speed_target, rpm
    double kp = 0, ki = 0;     // idle_pi_gains, m2/rpm, m2/(rpm s)
    double A0 = 0, A_max = 0;  // idle_bypass_area_base, idle_bypass_area_max
    double A_min = 0;          // idle_bypass_area_min (rev 7, F-1): lower bound of A_idle in every case
    double pedal_max = 0;      // idle_active_pedal_max
    double cut_rpm = 0, hyst_rpm = 0;
    double active_band_rpm = 500.0;  // spec §4.4: active below N_target + 500 rpm
    double stall_rpm = 0;            // idle_pi_stall_rpm (engineering rev 7 §4.4; added rev 6): low-speed reset below it (start or run)
};
const std::vector<std::string>& ecu_param_ids();
bool load_ecu_params(const ParamFile& p, EcuParams& e, std::vector<std::string>& errors);

struct EcuState {
    double I_idle = 0;            // hashed (row 5)
    std::uint8_t cutting = 0;     // limiter state, hashed (row 6)
    std::uint8_t fuel_cut = 1;    // hashed (row 6)
    std::uint8_t engine_on = 0;   // hashed (row 9)
};

struct EcuOut {
    double A_idle = 0;
    bool fuel_cut = true, limiter_active = false, idle_active = false;
};

struct EcuSwitches {
    bool freeze_idle_pi = false;  // hook 12: I_idle and A_idle held at the loaded fixture's values
    bool no_limiter = false;      // hook 12: the limiter never cuts
    double frozen_A_idle = 0;
};

// Idle PI (engineering rev 7 §4.4). Stall rule: N < idle_pi_stall_rpm with ignition start or run -> inactive,
// I_idle := 0 on every such tick, A_idle = A0. Other inactive cases freeze I_idle, A_idle = clamp(A0 + I, A_min, A_max).
// Active: clamping anti-windup (hold I when u >= A_max with e > 0, or u <= A_min with e < 0; u = A0 + Kp e + I_prev),
// else I <- clamp(I + Ki e dt, A_min - A0, A_max - A0); A_idle = clamp(A0 + Kp e + I, A_min, A_max).
// Precedence: --freeze-idle-pi > stall rule > frozen cases.
bool idle_pi_stall(const EcuParams& e, double rpm, Ignition ign);
bool idle_pi_active(const EcuParams& e, const EcuState& s, double alpha, int dyno_mode, double rpm, Ignition ign);

// One ECU update at the start of a tick. rpm is from the end of the previous tick.
EcuOut ecu_tick(const EcuParams& e, EcuState& s, double alpha, Ignition ign, int dyno_mode, double rpm, double dt,
                const EcuSwitches& sw);

// ---- dyno.absorber@1 ----
enum class DynoMode : std::uint8_t { None = 0, ConstantTorque = 1, ConstantSpeed = 2, Fan = 3 };

struct DynoConsts {  // core constants of dyno.absorber@1 (engineering §4.5), recorded with the package version
    static constexpr double Kp = 21.6, Ki = 720.0, T_max = 600.0, ramp_s = 0.2;
    static constexpr double N_ref_fan = 4400.0, T_ref_fan_default = 392.0;  // fan: setpoint is T_ref at N_ref
    static double k_fan_default();  // 392 N m at 4,400 rpm: 392 / (2 pi 4400 / 60)^2
};

struct DynoState {
    std::uint8_t mode = 0;  // hashed (row 7)
    double setpoint = 0;    // SI: N m (constant_torque), rad/s (constant_speed), k_fan N m s^2 (fan); hashed
    double I = 0;           // constant_speed PI integrator, hashed
    double ramp = 0;        // constant_torque ramp progress 0..1, hashed (row 10)
};

// Applies in.dyno_mode / in.dyno_setpoint (channel units: N m, rpm, k_fan) in submission order for the tick.
// Mode entry (contract C2.18 as amended): the stored setpoint resets to the mode default (constant_torque 0 N m,
// constant_speed = omega at entry, fan k_fan for 392 N m at 4,400 rpm); constant_speed I := 0; constant_torque
// ramp := 0. A setpoint change keeps I and the ramp (B4). Commands apply in submission order: send mode first.
// omega is the speed at the tick of entry (end of the previous tick).
void dyno_set_mode(DynoState& s, DynoMode m, double omega);
void dyno_set_setpoint(DynoState& s, double channel_value);

struct DynoSwitches {
    bool freeze_dyno_pi = false;  // hook 12: I and T_load held at the loaded fixture's values
    double frozen_T_load = 0;
};

// One dyno update at the start of a tick; omega from the end of the previous tick. Returns T_load >= 0, 0 at omega = 0.
double dyno_tick(DynoState& s, double omega, double dt, const DynoSwitches& sw);

}  // namespace vss
