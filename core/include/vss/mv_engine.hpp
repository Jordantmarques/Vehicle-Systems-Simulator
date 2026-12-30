// ice.mean_value@1: reduced-order RB26DETT model (engineering/ENG-001_engine_spec.md rev 7 §4).
// Pure right-hand side and torque/flow terms; the integrator (core.crank + RK4 substeps) and controllers are
// elsewhere. All parameters come from the package's parameter file (data/ is read only).
#pragma once
#include <string>
#include <vector>

#include "vss/params.hpp"

namespace vss {

struct MvParams {
    // geometry and gas
    double Vd = 0, Vm = 0, Tc = 0, R = 0, gamma = 0, p_amb = 0, sqrtRT = 0;
    // air path
    double A_max = 0, A_idle_max = 0, r_lin = 0, r_c = 0, psi_c = 0, psi_lin = 0, k_lin = 0;  // k_lin = psi_lin/(1-r_lin)
    double p_floor = 0;
    // combustion and friction
    double Q_lhv = 0, afr_part = 0, afr_full = 0, afr_a0 = 0, afr_a1 = 0;
    double eta_i_idle = 0, eta_i_full = 0, eta_i_p0 = 0, eta_i_p1 = 0;
    double fmep_c0 = 0, fmep_c1 = 0, fmep_c2 = 0, fade_rpm = 0;
    std::vector<double> ev_rpm, ev;
    // turbo (lumped)
    double dp_wg = 0, mdot_ref = 0, tau_t0 = 0, tau_t1 = 0, n_turbo_max = 0;
    // crank
    double J = 0, T_starter = 0, starter_cutout_rpm = 0;
};

// Parameter ids ice.mean_value@1 needs beyond the kinematic ones (ADR-001 §3).
const std::vector<std::string>& mv_engine_param_ids();
bool load_mv_params(const ParamFile& p, MvParams& m, std::vector<std::string>& errors);

// Regularised flow function Psi(r), r = downstream/upstream in [0, 1] (spec §4.2).
double mv_psi(const MvParams& m, double r);
// Signed throttle mass flow into the plenum, both directions (spec §4.2).
double mv_mdot_throttle(const MvParams& m, double A_eff, double p_b, double p_m);
double mv_eta_v(const MvParams& m, double rpm);  // linear in rpm, constant outside the table
double mv_eta_i(const MvParams& m, double p_m);
double mv_afr(const MvParams& m, double alpha);
double mv_fmep(const MvParams& m, double rpm);

enum class Ignition : int { Off = 0, Start = 1, Run = 2 };

// Inputs held for the whole tick (ZOH from pedals, ecu and dyno).
struct MvInputs {
    double alpha = 0;     // driver.accelerator
    double A_idle = 0;    // ecu.idle_area
    bool fuel_cut = true; // ecu.fuel_cut
    double T_load = 0;    // dyno.T_load
    Ignition ignition = Ignition::Off;
};

struct MvState {
    double omega = 0, p_m = 0, p_b = 0;
};

// Everything evaluated at one RHS point.
struct MvEval {
    double domega = 0, dp_m = 0, dp_b = 0;
    double mdot_thr = 0, mdot_cyl = 0, m_cyc = 0, p_b_ss = 0, tau_t = 0;
    double T_ind = 0, T_fric = 0, T_pump = 0, T_start = 0, T_load = 0;
    double rpm = 0;
    bool below_floor = false;  // p_m < plenum_pressure_floor: the tick is rejected (fault plenum_floor)
};

MvEval mv_rhs(const MvParams& m, const MvState& s, const MvInputs& u);

// Throttle-term eigenvalue d(dp_m/dt)/dp_m at a point (spec §5.1), regularised slope; for checks.
struct MvLambda {
    double thr = 0, cyl = 0, total = 0;
};
MvLambda mv_lambda(const MvParams& m, double A_eff, double p_b, double p_m, double rpm);

// Global bound over reachable states (ADR-001 §5.1): sqrt(R Tc)(A_max + A_idle,max)/V_m * k_reg
//   + eta_v,max * V_d * N_fault / (120 V_m), N_fault = 9,000 rpm.
inline constexpr double kOverspeedRpm = 9000.0;
double mv_lambda_max(const MvParams& m);

}  // namespace vss
