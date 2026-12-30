#include "vss/mv_engine.hpp"

#include <algorithm>
#include <cmath>

#include "vss/angle.hpp"

namespace vss {

const std::vector<std::string>& mv_engine_param_ids() {
    static const std::vector<std::string> ids = {
        "displacement", "bore", "valve_lift_profile_shape", "engine_inertia", "intake_volume_post_throttle",
        "charge_temperature", "ambient_pressure", "ambient_temperature", "gas_constant_air", "gamma_air",
        "throttle_effective_area_max", "flow_regularisation_ratio", "idle_bypass_area_max", "fuel_lhv", "afr_part_load",
        "afr_full_load", "afr_blend_pedal", "indicated_efficiency_idle", "indicated_efficiency_full_load",
        "indicated_efficiency_blend_pm", "fmep_coeffs", "friction_fade_rpm", "volumetric_eff_table",
        "boost_limit_wastegate", "turbo_boost_ref_airflow", "turbo_time_constant", "turbo_speed_illustrative_max",
        "starter_torque", "starter_cutout_rpm", "plenum_pressure_floor"};
    return ids;
}

static double psi_isentropic(double g, double r) {
    return std::sqrt(2.0 * g / (g - 1.0) * (std::pow(r, 2.0 / g) - std::pow(r, (g + 1.0) / g)));
}

bool load_mv_params(const ParamFile& p, MvParams& m, std::vector<std::string>& errors) {
    const size_t before = errors.size();
    try {
        m.Vd = p.number("displacement");
        m.Vm = p.number("intake_volume_post_throttle");
        m.Tc = p.number("charge_temperature");
        m.R = p.number("gas_constant_air");
        m.gamma = p.number("gamma_air");
        m.p_amb = p.number("ambient_pressure");
        m.sqrtRT = std::sqrt(m.R * m.Tc);
        m.A_max = p.number("throttle_effective_area_max");
        m.A_idle_max = p.number("idle_bypass_area_max");
        m.r_lin = p.number("flow_regularisation_ratio");
        m.r_c = std::pow(2.0 / (m.gamma + 1.0), m.gamma / (m.gamma - 1.0));
        m.psi_c = psi_isentropic(m.gamma, m.r_c);
        m.psi_lin = psi_isentropic(m.gamma, m.r_lin);
        m.k_lin = m.psi_lin / (1.0 - m.r_lin);
        m.p_floor = p.number("plenum_pressure_floor");
        m.Q_lhv = p.number("fuel_lhv");
        m.afr_part = p.number("afr_part_load");
        m.afr_full = p.number("afr_full_load");
        const auto ab = p.value("afr_blend_pedal").get<std::vector<double>>();
        m.afr_a0 = ab.at(0);
        m.afr_a1 = ab.at(1);
        m.eta_i_idle = p.number("indicated_efficiency_idle");
        m.eta_i_full = p.number("indicated_efficiency_full_load");
        const auto eb = p.value("indicated_efficiency_blend_pm").get<std::vector<double>>();
        m.eta_i_p0 = eb.at(0);
        m.eta_i_p1 = eb.at(1);
        const auto& f = p.value("fmep_coeffs");
        m.fmep_c0 = f.at("c0").get<double>();
        m.fmep_c1 = f.at("c1").get<double>();
        m.fmep_c2 = f.at("c2").get<double>();
        m.fade_rpm = p.number("friction_fade_rpm");
        const auto& t = p.value("volumetric_eff_table");
        m.ev_rpm = t.at("rpm").get<std::vector<double>>();
        m.ev = t.at("eta_v").get<std::vector<double>>();
        if (m.ev_rpm.size() != m.ev.size() || m.ev.size() < 2) errors.push_back("volumetric_eff_table: rpm and eta_v differ in length");
        for (size_t i = 1; i < m.ev_rpm.size(); ++i)
            if (!(m.ev_rpm[i] > m.ev_rpm[i - 1])) errors.push_back("volumetric_eff_table: rpm not strictly increasing");
        m.dp_wg = p.number("boost_limit_wastegate");
        m.mdot_ref = p.number("turbo_boost_ref_airflow");
        const auto& tt = p.value("turbo_time_constant");
        m.tau_t0 = tt.at("at_zero_flow").get<double>();
        m.tau_t1 = tt.at("at_ref_flow").get<double>();
        m.n_turbo_max = p.number("turbo_speed_illustrative_max");
        m.J = p.number("engine_inertia");
        m.T_starter = p.number("starter_torque");
        m.starter_cutout_rpm = p.number("starter_cutout_rpm");
    } catch (const std::exception& e) {
        errors.push_back(std::string("ice.mean_value@1: malformed parameter: ") + e.what());
    }
    if (errors.size() == before && !(m.r_lin > m.r_c && m.r_lin < 1.0))
        errors.push_back("flow_regularisation_ratio must lie between the critical ratio and 1");
    return errors.size() == before;
}

double mv_psi(const MvParams& m, double r) {
    if (r >= m.r_lin) return m.k_lin * (1.0 - r);
    if (r <= m.r_c) return m.psi_c;
    return psi_isentropic(m.gamma, r);
}

double mv_mdot_throttle(const MvParams& m, double A, double p_b, double p_m) {
    if (p_m <= p_b) return A * p_b / m.sqrtRT * mv_psi(m, p_m / p_b);
    return -A * p_m / m.sqrtRT * mv_psi(m, p_b / p_m);
}

double mv_eta_v(const MvParams& m, double n) {
    if (n <= m.ev_rpm.front()) return m.ev.front();
    for (size_t i = 1; i < m.ev_rpm.size(); ++i)
        if (n <= m.ev_rpm[i]) {
            const double f = (n - m.ev_rpm[i - 1]) / (m.ev_rpm[i] - m.ev_rpm[i - 1]);
            return m.ev[i - 1] + f * (m.ev[i] - m.ev[i - 1]);
        }
    return m.ev.back();
}

double mv_eta_i(const MvParams& m, double p_m) {
    const double x = std::clamp((p_m - m.eta_i_p0) / (m.eta_i_p1 - m.eta_i_p0), 0.0, 1.0);
    return m.eta_i_idle + (m.eta_i_full - m.eta_i_idle) * x;
}

double mv_afr(const MvParams& m, double a) {
    if (a <= m.afr_a0) return m.afr_part;
    if (a >= m.afr_a1) return m.afr_full;
    return m.afr_part + (a - m.afr_a0) / (m.afr_a1 - m.afr_a0) * (m.afr_full - m.afr_part);
}

double mv_fmep(const MvParams& m, double n) {
    const double k = n / 1000.0;
    return m.fmep_c0 + m.fmep_c1 * k + m.fmep_c2 * k * k;
}

MvEval mv_rhs(const MvParams& m, const MvState& s, const MvInputs& u) {
    MvEval e;
    e.rpm = s.omega * 60.0 / kTwoPi;
    e.below_floor = s.p_m < m.p_floor;
    const double A_eff = u.alpha * m.A_max + u.A_idle;
    e.mdot_thr = mv_mdot_throttle(m, A_eff, s.p_b, s.p_m);
    e.m_cyc = mv_eta_v(m, e.rpm) * s.p_m * m.Vd / (m.R * m.Tc);
    e.mdot_cyl = e.m_cyc * s.omega / kFourPi;
    e.dp_m = m.R * m.Tc / m.Vm * (e.mdot_thr - e.mdot_cyl);
    const double x = std::min(1.0, e.mdot_cyl / m.mdot_ref);
    e.p_b_ss = m.p_amb + m.dp_wg * std::min(1.0, (e.mdot_cyl / m.mdot_ref) * (e.mdot_cyl / m.mdot_ref));
    e.tau_t = m.tau_t0 - (m.tau_t0 - m.tau_t1) * std::max(0.0, x);
    e.dp_b = (e.p_b_ss - s.p_b) / e.tau_t;
    const double four_pi_vd = m.Vd / kFourPi;
    e.T_ind = u.fuel_cut ? 0.0 : mv_eta_i(m, s.p_m) * e.m_cyc * m.Q_lhv / (mv_afr(m, u.alpha) * kFourPi);
    const double fade = std::min(1.0, std::max(e.rpm, 0.0) / m.fade_rpm);  // engineering rev 7 §4.1: max(N, 0) (origin rev 4)
    e.T_fric = fade * mv_fmep(m, e.rpm) * four_pi_vd;
    e.T_pump = std::max(0.0, m.p_amb - s.p_m) * four_pi_vd;
    e.T_start = (u.ignition == Ignition::Start && e.rpm < m.starter_cutout_rpm) ? m.T_starter : 0.0;
    e.T_load = u.T_load;
    e.domega = (e.T_ind - e.T_fric - e.T_pump - e.T_load + e.T_start) / m.J;
    return e;
}

MvLambda mv_lambda(const MvParams& m, double A_eff, double p_b, double p_m, double rpm) {
    const double r = p_m / p_b;
    double dpsi;
    if (r >= m.r_lin) dpsi = -m.k_lin;
    else if (r <= m.r_c) dpsi = 0.0;
    else {
        const double h = 1e-7;
        dpsi = (psi_isentropic(m.gamma, r + h) - psi_isentropic(m.gamma, r - h)) / (2 * h);
    }
    MvLambda l;
    l.thr = m.sqrtRT * A_eff / m.Vm * dpsi;
    l.cyl = -mv_eta_v(m, rpm) * m.Vd * rpm / (120.0 * m.Vm);
    l.total = l.thr + l.cyl;
    return l;
}

double mv_lambda_max(const MvParams& m) {
    const double ev_max = *std::max_element(m.ev.begin(), m.ev.end());
    return m.sqrtRT * (m.A_max + m.A_idle_max) / m.Vm * m.k_lin + ev_max * m.Vd * kOverspeedRpm / (120.0 * m.Vm);
}

}  // namespace vss
