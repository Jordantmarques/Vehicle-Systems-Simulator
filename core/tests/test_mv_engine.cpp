// ice.mean_value@1 right-hand side against the vehicle_engineer's independent calculator
// (engineering/calc/ENG-001_steady_state.ps1, output ENG-001_steady_state.out.txt, regularised run r_lin 0.98).
// The steady solver below mirrors the calculator's procedure (bisection on p_m, fixed point on p_b) but calls the
// implementation's functions, so it checks the implementation's equations against the calculator's numbers.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "vss/angle.hpp"
#include "vss/mv_engine.hpp"
#include "vss_test.hpp"

using namespace vss;

static MvParams load() {
    ParamFile pf;
    std::vector<std::string> err;
    MvParams m;
    if (!pf.load(VSS_DATA_PARAMS, err) || !load_mv_params(pf, m, err)) {
        for (auto& e : err) std::printf("  %s\n", e.c_str());
        throw std::runtime_error("parameter load failed");
    }
    return m;
}

static double rad_s(double rpm) { return rpm * kTwoPi / 60.0; }

// Plenum balance mdot_thr = mdot_cyl at fixed p_b (the calculator's SolvePm).
static double solve_pm(const MvParams& m, double A, double pb, double n) {
    double lo = 1000.0, hi = pb;
    for (int i = 0; i < 200; ++i) {
        const double mid = 0.5 * (lo + hi);
        MvState s{rad_s(n), mid, pb};
        MvInputs u;
        u.alpha = 0;
        u.A_idle = A;  // total effective area passed as idle area with alpha = 0
        const auto e = mv_rhs(m, s, u);
        if (e.mdot_thr - e.mdot_cyl > 0) lo = mid;
        else hi = mid;
    }
    return 0.5 * (lo + hi);
}

struct Steady {
    double pm, pb, mc;
};
static Steady steady(const MvParams& m, double A, double n) {
    double pb = m.p_amb, pm = 0, mc = 0;
    for (int it = 0; it < 200; ++it) {
        pm = solve_pm(m, A, pb, n);
        MvState s{rad_s(n), pm, pb};
        MvInputs u;
        u.A_idle = A;
        const auto e = mv_rhs(m, s, u);
        mc = e.mdot_cyl;
        const double pb2 = e.p_b_ss;
        if (std::fabs(pb2 - pb) < 1e-6) break;
        pb = pb2;
    }
    return {pm, pb, mc};
}

static double t_brake(const MvParams& m, const Steady& s, double n, double alpha) {
    MvState st{rad_s(n), s.pm, s.pb};
    MvInputs u;
    u.alpha = alpha;
    u.fuel_cut = false;
    u.ignition = Ignition::Run;
    const auto e = mv_rhs(m, st, u);
    return e.T_ind - e.T_fric - e.T_pump;
}

TEST("flow function: choke constant, isentropic band, linear band, continuity and slope at r_lin") {
    const auto m = load();
    CHECK_NEAR(m.r_c, 0.528281787717174, 1e-14);
    CHECK_NEAR(m.psi_lin, 0.197845550570656, 1e-14);
    CHECK_NEAR(m.k_lin, 9.89227752853279, 1e-12);
    CHECK_NEAR(m.psi_c, 0.6847, 5e-5);
    CHECK(mv_psi(m, 0.1) == m.psi_c && mv_psi(m, m.r_c) == m.psi_c);
    CHECK_NEAR(mv_psi(m, m.r_lin - 1e-12), mv_psi(m, m.r_lin), 1e-9);  // continuous at r_lin
    CHECK(mv_psi(m, 1.0) == 0.0);
    // Reverse flow: antisymmetric in the linear band (C1 through r = 1).
    const double A = 1e-3, p = 1.0e5;
    CHECK_NEAR(mv_mdot_throttle(m, A, p, p * 0.999), -mv_mdot_throttle(m, A, p * 0.999, p), 1e-9);
    CHECK(mv_mdot_throttle(m, A, p, p) == 0.0);
}

TEST("tables and blends: eta_v linear, constant outside; eta_i and AFR blends; FMEP; f_fade at N <= 0") {
    const auto m = load();
    CHECK(mv_eta_v(m, 0) == 0.70 && mv_eta_v(m, 9000) == 0.66 && mv_eta_v(m, 4400) == 0.8743);
    CHECK_NEAR(mv_eta_v(m, 1050), 0.74, 1e-12);
    CHECK(mv_eta_i(m, 20000) == 0.30 && mv_eta_i(m, 2e5) == 0.36);
    CHECK(mv_afr(m, 0.5) == 14.7 && mv_afr(m, 1.0) == 12.0);
    CHECK_NEAR(mv_afr(m, 0.85), 13.35, 1e-12);
    MvState s{-1.0, 50000, 101325};  // an RK4 stage at omega < 0
    MvInputs u;
    const auto e = mv_rhs(m, s, u);
    CHECK(e.T_fric == 0.0);  // rev 4: friction never adds torque at N <= 0
}

TEST("steady points reproduce ENG-001_steady_state.out.txt (regularised, tuned eta_v)") {
    const auto m = load();
    // Idle bypass for zero net torque at 950 rpm, alpha 0 (calculator: 1.86605512671849E-05 m2).
    double lo = 1e-6, hi = 5e-4;
    for (int i = 0; i < 80; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (t_brake(m, steady(m, mid, 950), 950, 0) < 0) lo = mid;
        else hi = mid;
    }
    const double A_idle = 0.5 * (lo + hi);
    std::printf("  idle bypass area %.15g m2 (calculator 1.86605512671849e-05)\n", A_idle);
    CHECK_NEAR(A_idle, 1.86605512671849e-05, 1e-15);
    struct Row {
        const char* name;
        double n, alpha, pb_kPa, pm_kPa, mdot, Tb, lam_thr, lam_cyl;
    };
    const Row rows[] = {
        {"idle", 950, 0, 101.41, 26.129, 0.0043, -0.0, 0.0, -5.9},
        {"part a=0.10 3000", 3000, 0.10, 126.9, 121.559, 0.0743, 216.56, -238.0, -22.0},
        {"part a=0.03 3000", 3000, 0.03, 111.78, 77.715, 0.0475, 110.85, -13.0, -22.0},
        {"part a=0.30 3000", 3000, 0.30, 129.98, 128.674, 0.0786, 231.47, -2156.9, -22.0},
        {"part a=0.10 1500", 1500, 0.10, 105.2, 103.788, 0.0289, 171.72, -733.7, -10.0},
        {"WOT 4400", 4400, 1, 170.32, 169.543, 0.1554, 392.02, -7137.9, -32.9},
        {"WOT 6800", 6800, 1, 170.32, 169.301, 0.2035, 289.31, -7137.9, -43.2},
        {"WOT 7999", 7999, 1, 170.32, 169.253, 0.2129, 225.75, -7137.9, -45.2},
    };
    for (const auto& r : rows) {
        const double A = r.alpha * m.A_max + A_idle;
        const auto s = steady(m, A, r.n);
        const double tb = t_brake(m, s, r.n, r.alpha);
        const auto l = mv_lambda(m, A, s.pb, s.pm, r.n);
        // Tolerances = half the calculator's printed rounding step.
        const bool ok = std::fabs(s.pb / 1000 - r.pb_kPa) <= 0.005 + 1e-9 && std::fabs(s.pm / 1000 - r.pm_kPa) <= 0.0005 + 1e-9 &&
                        std::fabs(s.mc - r.mdot) <= 0.00005 + 1e-9 && std::fabs(tb - r.Tb) <= 0.005 + 1e-9 &&
                        std::fabs(l.thr - r.lam_thr) <= 0.05 + 1e-9 && std::fabs(l.cyl - r.lam_cyl) <= 0.05 + 1e-9;
        std::printf("  %-18s pb %.3f kPa pm %.4f kPa mdot %.5f Tb %.4f lam %.2f + %.2f\n", r.name, s.pb / 1000, s.pm / 1000, s.mc, tb,
                    l.thr, l.cyl);
        CHECK_MSG(ok, "%s differs from the calculator", r.name);
    }
    // C1 / C2 anchors (gating is V-10 on the integrated model; this is the steady-equation check).
    const double t44 = t_brake(m, steady(m, m.A_max + A_idle, 4400), 4400, 1);
    const double t68 = t_brake(m, steady(m, m.A_max + A_idle, 6800), 6800, 1);
    const double target68 = 206000.0 / rad_s(6800);
    // The calculator prints residual = round(100 (round(Tb, 2) - T) / T, 3); same procedure here.
    auto r2 = [](double x) { return std::round(x * 100) / 100; };
    auto r3 = [](double x) { return std::round(x * 1000) / 1000; };
    const double res44 = r3(100 * (r2(t44) - 392) / 392), res68 = r3(100 * (r2(t68) - target68) / target68);
    std::printf("  residual 4400 %+.3f %%, 6800 %+.3f %% (unrounded %+.4f %%, %+.4f %%; calculator +0.005 %%, +0.008 %%)\n", res44,
                res68, 100 * (t44 - 392) / 392, 100 * (t68 - target68) / target68);
    CHECK(res44 == 0.005);
    CHECK(res68 == 0.008);
}

TEST("lambda_max and load-time n_sub (ADR-001 §5.1)") {
    const auto m = load();
    const double lm = mv_lambda_max(m);
    const int n_sub = std::max(8, static_cast<int>(std::ceil(lm * 0.001 / 1.0)));
    std::printf("  lambda_max = %.1f 1/s, n_sub = %d (ADR: about 7.31e3, n_sub 8)\n", lm, n_sub);
    CHECK(lm > 7.2e3 && lm < 7.4e3);
    CHECK(n_sub == 8);
}

TEST("RHS signs and gates: fuel cut, starter, floor flag, plenum filling") {
    const auto m = load();
    MvState s{rad_s(300), 101325, 101325};
    MvInputs u;
    u.ignition = Ignition::Start;
    auto e = mv_rhs(m, s, u);
    CHECK(e.T_start == m.T_starter && e.T_ind == 0.0);
    s.omega = rad_s(450);
    e = mv_rhs(m, s, u);
    CHECK(e.T_start == 0.0);
    s.p_m = 999.0;
    CHECK(mv_rhs(m, s, u).below_floor);
    s = {rad_s(950), 30000, 101325};
    u.A_idle = 1.87e-5;
    e = mv_rhs(m, s, u);
    CHECK(e.mdot_thr > 0);
    CHECK(e.domega < 0);  // fuel cut (default) at idle speed: decelerates
}

VSS_TEST_MAIN
