// Integrated engine tick (I1b step 2): C1/C2 on the integrated model through the constant_speed dyno, the D4
// energy balance, the shared integrator's equivalence with the I1a crank for N = 1, the clamp, and the fault guard.
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "vss/crank.hpp"
#include "vss/mv_model.hpp"
#include "vss/rk4_crank.hpp"
#include "m1_replica.hpp"
#include "vss_test.hpp"

using namespace vss;

static MvConfig load() {
    ParamFile pf;
    std::vector<std::string> err;
    MvConfig c;
    if (!pf.load(VSS_DATA_PARAMS, err) || !load_mv_params(pf, c.mv, err) || !load_ecu_params(pf, c.ecu, err)) {
        for (auto& e : err) std::printf("  %s\n", e.c_str());
        throw std::runtime_error("parameter load failed");
    }
    return c;
}

static double rad_s(double rpm) { return rpm * kTwoPi / 60.0; }
static double rpm_of(double w) { return w * 60.0 / kTwoPi; }
static constexpr double kDt = 0.001;
static constexpr int kSub = 8;

// Runs WOT on the constant_speed dyno and returns the mean T_load over the last second (= T_brake at steady state).
static double wot_brake(const MvConfig& c, double n_set, double seconds, double* rpm_dev) {
    MvFullState s;
    s.omega = rad_s(n_set);
    s.p_m = s.p_b = c.mv.p_amb;
    s.ecu.engine_on = 1;
    dyno_set_mode(s.dyno, DynoMode::ConstantSpeed, s.omega);
    dyno_set_setpoint(s.dyno, n_set);
    std::vector<EventRecord> ev;
    MvSwitches sw;
    const auto ticks = static_cast<std::int64_t>(seconds / kDt);
    double sum = 0, dev = 0;
    std::int64_t n = 0;
    for (std::int64_t k = 0; k < ticks; ++k) {
        const auto o = mv_tick(c, s, 1.0, Ignition::Run, kDt, kSub, nullptr, k, ev, sw);
        if (o.fault != Fault::None) throw std::runtime_error(fault_name(o.fault));
        if (k >= ticks - 1000) {
            sum += o.T_load;
            dev = std::max(dev, std::fabs(rpm_of(s.omega) - n_set));
            ++n;
        }
    }
    if (rpm_dev) *rpm_dev = dev;
    return sum / static_cast<double>(n);
}

TEST("rk4_crank_tick<1> is bit-identical to the I1a crank_rk4_tick (layout-1 hashes unchanged)") {
    // Prescribed-speed law of the I1a test package (tau 0.5 s, 900 -> 6000 rpm target).
    const double tau = 0.5, w_t = rad_s(6000);
    CrankState a;
    a.omega = rad_s(900);
    std::array<double, 1> x{a.omega};
    UnwrappedAngle tb;
    std::vector<EventRecord> ev;
    int clamps = 0;
    for (int k = 0; k < 20000; ++k) {
        crank_rk4_tick(a, [&](double w) { return (w_t - w) / tau; }, kDt, kSub, nullptr, k, ev);
        rk4_crank_tick<1>(
            x, tb,
            [&](const std::array<double, 1>& y, std::array<double, 1>& d, double) {
                d[0] = (w_t - y[0]) / tau;
                return true;
            },
            [&](double) { ++clamps; }, kDt, kSub, nullptr, k, ev);
    }
    CHECK(a.omega == x[0]);
    CHECK(a.theta.rev == tb.rev && a.theta.frac == tb.frac);
    CHECK(clamps == 0);
}

// R11 M-1 (ADR §5.1, contract C2.22): the overspeed guard runs on every RHS evaluation and at every substep end, not
// only at the end of the tick. This test exercises the integrator's two rejection points with synthetic RHSs and
// guard lambdas of its own (R11b: it does not protect the production guards; the tests after it do). Synthetic
// autonomous RHS: domega = +K at or below omega0, -M above it (M > K). From
// omega0 just below the limit, stage 2 (omega0 + h K / 2) is above the limit, while the substep end
// omega0 + h (K - M) / 2 is below it, so an end-of-tick check alone never sees the crossing.
TEST("M-1: a stage omega above the overspeed limit rejects the tick (end-of-tick omega below it); state restored") {
    const double w0 = kOverspeedOmega - 1.0, K = 4000.0, M = 8000.0, h = kDt;  // one substep
    auto f = [&](const std::array<double, 1>& x, std::array<double, 1>& d) { d[0] = x[0] <= w0 ? K : -M; };
    // Without any guard: the crossing is invisible at the end of the tick.
    std::array<double, 1> x{w0};
    UnwrappedAngle th;
    std::vector<EventRecord> ev;
    std::vector<double> stage_omega;
    rk4_crank_tick<1>(
        x, th,
        [&](const std::array<double, 1>& y, std::array<double, 1>& d, double) {
            stage_omega.push_back(y[0]);
            f(y, d);
            return true;
        },
        [](double) {}, h, 1, nullptr, 0, ev);
    CHECK(stage_omega.size() == 4 && stage_omega[1] > kOverspeedOmega);
    CHECK(x[0] < kOverspeedOmega && state_fault(x[0], 0, 0, 0) == Fault::None);
    std::printf("  stage omegas %.3f %.3f %.3f %.3f rad/s, end %.3f, limit %.3f\n", stage_omega[0], stage_omega[1],
                stage_omega[2], stage_omega[3], x[0], kOverspeedOmega);
    // With the guard as mv_tick and Sim apply it: rejected in the stage-2 RHS evaluation, reported as overspeed;
    // the caller restores its start-of-tick copy, so nothing of the tick survives.
    const std::array<double, 1> saved_x{w0};
    const UnwrappedAngle saved_th;
    x = saved_x;
    th = saved_th;
    Fault fault = Fault::None;
    int evals = 0;
    const bool ok = rk4_crank_tick<1>(
        x, th,
        [&](const std::array<double, 1>& y, std::array<double, 1>& d, double) {
            ++evals;
            fault = state_fault(y[0], 0, 0, 0);
            if (fault != Fault::None) return false;
            f(y, d);
            return true;
        },
        [](double) {},
        [&](const std::array<double, 1>& y) {
            fault = state_fault(y[0], 0, 0, 0);
            return fault == Fault::None;
        },
        h, 1, nullptr, 0, ev);
    CHECK(!ok && fault == Fault::Overspeed && evals == 2);
    if (!ok) {
        x = saved_x;
        th = saved_th;
    }
    CHECK(x[0] == w0 && th.rev == 0 && th.frac == 0.0 && ev.empty());
    // Substep-end-only crossing (R11b: all four stages below the limit): k1 = k2 = k3 = 0 keeps every stage at
    // omega0, k4 = 6000 rad/s^2 puts the end of substep 1 at omega0 + h k4 / 6 = omega0 + 0.5 rad/s, above the limit.
    // The RHS guard sees no crossing; only the substep-end check rejects, before substep 2 is evaluated.
    std::array<double, 1> y{kOverspeedOmega - 0.25};
    fault = Fault::None;
    int ends = 0, calls = 0;
    double stage_max = 0;
    const bool ok2 = rk4_crank_tick<1>(
        y, th,
        [&](const std::array<double, 1>& z, std::array<double, 1>& d, double) {
            stage_max = std::max(stage_max, z[0]);
            fault = state_fault(z[0], 0, 0, 0);
            if (fault != Fault::None) return false;
            d[0] = (++calls % 4 == 0) ? 6000.0 : 0.0;
            return true;
        },
        [](double) {},
        [&](const std::array<double, 1>& e) {
            ++ends;
            fault = state_fault(e[0], 0, 0, 0);
            return fault == Fault::None;
        },
        h, 2, nullptr, 0, ev);
    CHECK(!ok2 && fault == Fault::Overspeed && ends == 1 && calls == 4 && stage_max < kOverspeedOmega);
}

static bool same_state(const MvFullState& a, const MvFullState& b) {
    return a.omega == b.omega && a.p_m == b.p_m && a.p_b == b.p_b && a.theta.rev == b.theta.rev &&
           a.theta.frac == b.theta.frac && a.ecu.I_idle == b.ecu.I_idle && a.ecu.cutting == b.ecu.cutting &&
           a.ecu.fuel_cut == b.ecu.fuel_cut && a.ecu.engine_on == b.ecu.engine_on && a.dyno.mode == b.dyno.mode &&
           a.dyno.setpoint == b.dyno.setpoint && a.dyno.I == b.dyno.I && a.dyno.ramp == b.dyno.ramp;
}

// R11b, production mv_tick: a stage-only crossing. At WOT with the limiter off and boost built up, the RK4 stage
// omegas of the last substep run ahead of its end, so there is a start speed where some stage is above the limit
// while every substep end and the tick end are below it. Only the RHS-evaluation guard can reject this tick: with it
// removed (mutant), the tick-end check passes and the test fails. Both alpha = 1 and alpha = 0 (overrun) are covered.
TEST("M-1 (R11b): production mv_tick rejects a stage-only overspeed crossing; full state and events restored") {
    const MvConfig c = load();
    for (const double alpha : {1.0, 0.0}) {
        MvFullState s0;
        s0.p_m = s0.p_b = 180000.0;
        s0.ecu.engine_on = 1;
        s0.ecu.fuel_cut = 0;
        s0.theta.frac = 1.0;
        MvSwitches sw;
        sw.ecu.no_limiter = true;
        auto rep = [&](double w) {
            MvFullState s = s0;
            s.omega = w;
            return vss_test::mv_replica(c, s, alpha, Ignition::Run, kDt, kSub, sw);
        };
        // The replica reproduces production on a tick that does not fault.
        {
            MvFullState s = s0;
            s.omega = kOverspeedOmega - 10.0;
            std::vector<EventRecord> ev;
            const auto o = mv_tick(c, s, alpha, Ignition::Run, kDt, kSub, nullptr, 0, ev, sw);
            CHECK(o.fault == Fault::None && s.omega == rep(kOverspeedOmega - 10.0).omega_end);
        }
        const double w = vss_test::find_stage_only_crossing(rep, kOverspeedOmega - 5.0, kOverspeedOmega + 5.0);
        CHECK_MSG(w > 0, "alpha %.0f: no stage-only crossing found", alpha);
        if (w <= 0) continue;
        const auto t = rep(w);
        std::printf("  alpha %.0f: omega0 = limit %+.3e, stage max = limit %+.3e, substep ends max = limit %+.3e, "
                    "tick end = limit %+.3e rad/s\n",
                    alpha, w - kOverspeedOmega, t.stage_max - kOverspeedOmega, t.end_max - kOverspeedOmega,
                    t.omega_end - kOverspeedOmega);
        CHECK(t.stage_max > kOverspeedOmega && t.end_max < kOverspeedOmega && t.omega_end < kOverspeedOmega);
        MvFullState s = s0;
        s.omega = w;
        const MvFullState saved = s;
        std::vector<EventRecord> ev(1);  // a record from an earlier tick must survive, nothing of this tick
        ev[0].tick = -7;
        const auto o = mv_tick(c, s, alpha, Ignition::Run, kDt, kSub, nullptr, 0, ev, sw);
        CHECK_MSG(o.fault == Fault::Overspeed, "alpha %.0f: fault %s", alpha, fault_name(o.fault));
        CHECK(same_state(s, saved) && ev.size() == 1 && ev[0].tick == -7);
    }
}

TEST("C1 / C2 on the integrated model: WOT, constant_speed dyno, steady (V-10 prediction, gate +-1 %)") {
    const auto c = load();
    double d44 = 0, d68 = 0;
    const double t44 = wot_brake(c, 4400, 10.0, &d44);
    const double t68 = wot_brake(c, 6800, 10.0, &d68);
    const double target68 = 206000.0 / rad_s(6800);
    const double r44 = 100 * (t44 - 392.0) / 392.0, r68 = 100 * (t68 - target68) / target68;
    std::printf("  C1 4400 rpm: T_brake %.4f N m (%+.4f %%), |N - N_set| <= %.2e rpm in the last second\n", t44, r44, d44);
    std::printf("  C2 6800 rpm: T_brake %.4f N m (%+.4f %%), P %.3f kW, |N - N_set| <= %.2e rpm\n", t68, r68,
                t68 * rad_s(6800) / 1000, d68);
    CHECK(std::fabs(r44) <= 1.0 && std::fabs(r68) <= 1.0);
    // Same steady point as the equation check (calculator +0.005 % / +0.008 %; A0 1.87e-5 vs solved 1.8661e-5).
    CHECK(std::fabs(r44 - 0.0062) < 0.01 && std::fabs(r68 - 0.0067) < 0.01);
}

TEST("D4 energy balance over a mixed run (start, WOT, cut, off) closes to the D4 tolerance") {
    const auto c = load();
    MvFullState s;
    s.p_m = s.p_b = c.mv.p_amb;
    std::vector<EventRecord> ev;
    MvSwitches sw;
    MvWork tot;
    double w_max = 0;
    const double ke0 = 0.5 * c.mv.J * s.omega * s.omega;
    for (std::int64_t k = 0; k < 9000; ++k) {
        const Ignition ign = k < 1500 ? Ignition::Start : (k < 7000 ? Ignition::Run : Ignition::Off);
        const double a = (k >= 2500 && k < 4500) ? 1.0 : 0.0;
        const auto o = mv_tick(c, s, a, ign, kDt, kSub, nullptr, k, ev, sw);
        CHECK(o.fault == Fault::None);
        tot.ind += o.work.ind;
        tot.fric += o.work.fric;
        tot.pump += o.work.pump;
        tot.load += o.work.load;
        tot.start += o.work.start;
        tot.clamp += o.work.clamp;
        w_max = std::max(w_max, s.omega);
        if (k == 4499) {  // window t0 = 0 .. end of the WOT segment: |dKE| large, residual is quadrature error
            const double dk = 0.5 * c.mv.J * s.omega * s.omega - ke0;
            const double r = tot.ind - tot.fric - tot.pump - tot.load + tot.start - tot.clamp;
            std::printf("  window 0..4.5 s: dKE %.6f J, works %.6f J, residual %.3e J (tol %.3e)\n", dk, r, dk - r, 1e-3 * std::fabs(dk));
            CHECK(std::fabs(dk - r) <= 1e-3 * std::fabs(dk));
        }
    }
    const double dke = 0.5 * c.mv.J * s.omega * s.omega - ke0;
    const double rhs = tot.ind - tot.fric - tot.pump - tot.load + tot.start - tot.clamp;
    const double tol = 1e-3 * std::max(std::fabs(dke), 0.5 * c.mv.J * w_max * w_max * 1e-3);
    std::printf("  dKE %.6f J, works %.6f J, residual %.3e J (tol %.3e), max %.0f rpm, end %.1f rpm, W_clamp %.3e\n", dke, rhs,
                dke - rhs, tol, rpm_of(w_max), rpm_of(s.omega), tot.clamp);
    CHECK(std::fabs(dke - rhs) <= tol);
}

TEST("D5: ignition off at 3000 rpm: omega reaches 0, never negative, theta never decreases (per substep)") {
    const auto c = load();
    MvFullState s;
    s.omega = rad_s(3000);
    s.p_m = 40000;
    s.p_b = c.mv.p_amb;
    s.ecu.engine_on = 1;
    std::vector<EventRecord> ev;
    MvSwitches sw;
    int clamped = 0;
    std::int64_t stop_tick = -1;
    UnwrappedAngle prev = s.theta;
    bool mono = true, nonneg = true;
    for (std::int64_t k = 0; k < 6000; ++k) {
        const auto o = mv_tick(c, s, 0.0, Ignition::Off, kDt, kSub, nullptr, k, ev, sw);
        CHECK(o.fault == Fault::None);
        clamped += o.clamped_substeps;
        nonneg = nonneg && s.omega >= 0.0;
        mono = mono && (s.theta.rev > prev.rev || (s.theta.rev == prev.rev && s.theta.frac >= prev.frac));
        prev = s.theta;
        if (stop_tick < 0 && s.omega == 0.0) stop_tick = k;
    }
    std::printf("  stopped at tick %lld, clamped substeps %d, omega end %.3g\n", static_cast<long long>(stop_tick), clamped, s.omega);
    CHECK(stop_tick > 0 && nonneg && mono && s.omega == 0.0);
}

TEST("fault guard: overspeed, plenum floor and injected faults restore the start-of-tick state, no events kept") {
    const auto c = load();
    MvSwitches sw;
    sw.ecu.no_limiter = true;  // hook 12: WOT without the limiter must trip the 9,000 rpm guard
    MvFullState s;
    s.omega = rad_s(8800);
    s.p_m = s.p_b = 170000;
    s.ecu.engine_on = 1;
    std::vector<EventRecord> ev;
    Fault f = Fault::None;
    std::int64_t k = 0;
    MvFullState before;
    for (; k < 5000 && f == Fault::None; ++k) {
        before = s;
        f = mv_tick(c, s, 1.0, Ignition::Run, kDt, kSub, nullptr, k, ev, sw).fault;
    }
    std::printf("  overspeed at tick %lld, N held at %.2f rpm\n", static_cast<long long>(k - 1), rpm_of(s.omega));
    CHECK(f == Fault::Overspeed);
    CHECK(s.omega == before.omega && s.p_m == before.p_m && s.theta.frac == before.theta.frac &&
          s.ecu.I_idle == before.ecu.I_idle && s.dyno.I == before.dyno.I);

    MvFullState p;
    p.omega = rad_s(3000);
    p.p_m = 999.0;  // below the floor
    p.p_b = c.mv.p_amb;
    const MvFullState p0 = p;
    CHECK(mv_tick(c, p, 0, Ignition::Run, kDt, kSub, nullptr, 0, ev, MvSwitches{}).fault == Fault::PlenumFloor);
    CHECK(p.omega == p0.omega && p.p_m == p0.p_m);

    MvSwitches inj;
    inj.inject_fault_tick = 3;
    MvFullState q;
    q.omega = rad_s(2000);
    q.p_m = 50000;
    q.p_b = c.mv.p_amb;
    q.ecu.engine_on = 1;
    std::vector<EventRecord> ev2;
    // An event detector is not needed to show the rollback of the event vector: push a sentinel and check size.
    ev2.push_back(EventRecord{});
    Fault g = Fault::None;
    std::int64_t t = 0;
    MvFullState qb;
    for (; t < 10 && g == Fault::None; ++t) {
        qb = q;
        g = mv_tick(c, q, 0.1, Ignition::Run, kDt, kSub, nullptr, t, ev2, inj).fault;
    }
    CHECK(g == Fault::Nonfinite && t - 1 == 3 && q.omega == qb.omega && q.ecu.I_idle == qb.ecu.I_idle && ev2.size() == 1);
}

VSS_TEST_MAIN
