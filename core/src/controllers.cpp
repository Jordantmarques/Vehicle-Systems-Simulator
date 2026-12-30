#include "vss/controllers.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "vss/angle.hpp"

namespace vss {

const std::vector<std::string>& ecu_param_ids() {
    static const std::vector<std::string> ids = {"idle_speed_target",   "idle_pi_gains",         "idle_bypass_area_base",
                                                 "idle_bypass_area_max", "idle_active_pedal_max", "rev_limit_fuel_cut",
                                                 "rev_limit_hysteresis",  "idle_pi_stall_rpm",
                                                 "idle_bypass_area_min"};
    return ids;
}

bool load_ecu_params(const ParamFile& p, EcuParams& e, std::vector<std::string>& errors) {
    try {
        e.N_target = p.number("idle_speed_target");
        e.kp = p.value("idle_pi_gains").at("kp").get<double>();
        e.ki = p.value("idle_pi_gains").at("ki").get<double>();
        e.A0 = p.number("idle_bypass_area_base");
        e.A_max = p.number("idle_bypass_area_max");
        e.pedal_max = p.number("idle_active_pedal_max");
        e.cut_rpm = p.number("rev_limit_fuel_cut");
        e.hyst_rpm = p.number("rev_limit_hysteresis");
        e.stall_rpm = p.number("idle_pi_stall_rpm");  // engineering rev 7 §4.4 (added rev 6, data E6), required
        e.A_min = p.number("idle_bypass_area_min");   // engineering rev 7 §4.4 (data E7), required
    } catch (const std::exception& x) {
        errors.push_back(std::string("ecu.basic_ice@1: malformed parameter: ") + x.what());
        return false;
    }
    if (!(e.A_min > 0.0 && e.A_min < e.A0 && e.A0 < e.A_max)) {  // rev 7 load-time check
        char buf[200];
        std::snprintf(buf, sizeof buf,
                      "ecu.basic_ice@1: needs 0 < idle_bypass_area_min < idle_bypass_area_base < idle_bypass_area_max "
                      "(got %.6g, %.6g, %.6g m2)",
                      e.A_min, e.A0, e.A_max);
        errors.push_back(buf);
        return false;
    }
    return true;
}

bool idle_pi_stall(const EcuParams& e, double rpm, Ignition ign) {
    return (ign == Ignition::Start || ign == Ignition::Run) && rpm < e.stall_rpm;  // engineering rev 7 §4.4 (stall rule; origin rev 5)
}

bool idle_pi_active(const EcuParams& e, const EcuState& s, double alpha, int dyno_mode, double rpm, Ignition ign) {
    return s.engine_on && alpha < e.pedal_max && dyno_mode == 0 && !idle_pi_stall(e, rpm, ign) && rpm >= e.stall_rpm &&
           rpm < e.N_target + e.active_band_rpm;
}

EcuOut ecu_tick(const EcuParams& e, EcuState& s, double alpha, Ignition ign, int dyno_mode, double rpm, double dt,
                const EcuSwitches& sw) {
    // engine_on (contract C2.15 §7 B1): true from ignition = start, stays true in run, false at off.
    if (ign == Ignition::Start) s.engine_on = 1;
    else if (ign == Ignition::Off) s.engine_on = 0;
    // Limiter with hysteresis, at the tick boundary (spec §4.3).
    if (sw.no_limiter) s.cutting = 0;
    else if (!s.cutting && rpm >= e.cut_rpm) s.cutting = 1;
    else if (s.cutting && rpm <= e.cut_rpm - e.hyst_rpm) s.cutting = 0;
    s.fuel_cut = (!s.engine_on || s.cutting) ? 1 : 0;
    EcuOut o;
    o.fuel_cut = s.fuel_cut != 0;
    o.limiter_active = s.cutting != 0;
    o.idle_active = idle_pi_active(e, s, alpha, dyno_mode, rpm, ign);
    // Precedence (lead ruling after R3d): --freeze-idle-pi holds I_idle and A_idle entirely, even below the stall
    // threshold; otherwise the stall reset wins over every frozen-PI case (pedal, dyno mode, speed band).
    if (sw.freeze_idle_pi) {
        o.A_idle = sw.frozen_A_idle;
        return o;
    }
    if (idle_pi_stall(e, rpm, ign)) {  // low-speed reset, stateless; A_idle = A0 (>= A_min by the load check)
        s.I_idle = 0.0;
        o.A_idle = std::clamp(e.A0, e.A_min, e.A_max);
    } else if (o.idle_active) {
        const double err = e.N_target - rpm;
        const double u = e.A0 + e.kp * err + s.I_idle;  // with I from the previous tick
        const bool hold = (u >= e.A_max && err > 0) || (u <= e.A_min && err < 0);  // rev 7 anti-windup
        if (!hold) s.I_idle = std::clamp(s.I_idle + e.ki * err * dt, e.A_min - e.A0, e.A_max - e.A0);
        o.A_idle = std::clamp(e.A0 + e.kp * err + s.I_idle, e.A_min, e.A_max);
    } else {
        o.A_idle = std::clamp(e.A0 + s.I_idle, e.A_min, e.A_max);
    }
    return o;
}

double DynoConsts::k_fan_default() {
    const double w = N_ref_fan * kTwoPi / 60.0;
    return T_ref_fan_default / (w * w);
}

void dyno_set_mode(DynoState& s, DynoMode m, double omega) {
    const auto v = static_cast<std::uint8_t>(m);
    if (v == s.mode) return;
    s.mode = v;
    // The stored setpoint is in the new mode's SI unit, so mode entry starts from the mode's default (contract C2.18
    // as amended): none / constant_torque 0, constant_speed omega at entry (bumpless), fan k_fan(392 N m at 4,400 rpm).
    switch (m) {
        case DynoMode::Fan: s.setpoint = DynoConsts::k_fan_default(); break;
        case DynoMode::ConstantSpeed: s.setpoint = omega; break;
        default: s.setpoint = 0.0; break;
    }
    if (m == DynoMode::ConstantSpeed) s.I = 0.0;
    if (m == DynoMode::ConstantTorque) s.ramp = 0.0;
}

void dyno_set_setpoint(DynoState& s, double v) {
    switch (static_cast<DynoMode>(s.mode)) {
        case DynoMode::ConstantSpeed: s.setpoint = v * kTwoPi / 60.0; break;  // rpm -> rad/s
        case DynoMode::Fan: {                                                  // T_ref at 4,400 rpm -> k_fan
            const double w = DynoConsts::N_ref_fan * kTwoPi / 60.0;
            s.setpoint = v / (w * w);
            break;
        }
        default: s.setpoint = v; break;  // N m
    }
}

double dyno_tick(DynoState& s, double omega, double dt, const DynoSwitches& sw) {
    if (sw.freeze_dyno_pi) return omega > 0.0 ? sw.frozen_T_load : 0.0;
    double T = 0.0;
    switch (static_cast<DynoMode>(s.mode)) {
        case DynoMode::None: break;
        case DynoMode::ConstantTorque:
            s.ramp = std::min(1.0, s.ramp + dt / DynoConsts::ramp_s);
            T = s.ramp * std::max(0.0, s.setpoint);
            break;
        case DynoMode::ConstantSpeed: {
            const double e = omega - s.setpoint;
            const double u = DynoConsts::Kp * e + s.I;
            T = std::clamp(u, 0.0, DynoConsts::T_max);
            const bool hold = (u >= DynoConsts::T_max && e > 0) || (u <= 0.0 && e < 0);  // conditional integration
            if (!hold) s.I = std::clamp(s.I + DynoConsts::Ki * e * dt, 0.0, DynoConsts::T_max);
            break;
        }
        case DynoMode::Fan: {
            T = std::max(0.0, s.setpoint) * omega * omega;
            break;
        }
    }
    return omega > 0.0 ? std::max(0.0, T) : 0.0;  // absorb only; no load at omega = 0
}

}  // namespace vss
