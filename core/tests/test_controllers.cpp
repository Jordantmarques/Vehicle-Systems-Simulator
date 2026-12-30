// I1b step 3: ecu.basic_ice@1 and dyno.absorber@1 on the integrated model (engineering rev 5 §4.3-§4.6, §7 D1, D3, D6).
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "vss/mv_model.hpp"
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

struct Runner {
    MvConfig c;
    MvFullState s;
    MvSwitches sw;
    std::vector<EventRecord> ev;
    std::int64_t k = 0;
    MvTickOut last;
    explicit Runner(MvConfig cc) : c(std::move(cc)) { s.p_m = s.p_b = c.mv.p_amb; }
    void tick(double a, Ignition ign) {
        last = mv_tick(c, s, a, ign, kDt, kSub, nullptr, k++, ev, sw);
        if (last.fault != Fault::None) throw std::runtime_error(fault_name(last.fault));
    }
    double rpm() const { return rpm_of(s.omega); }
};

// engine_off + 1.5 s start + run at alpha = 0 (the idle_warm generation procedure, contract C2.15 §7 B5).
static Runner idle_warm(const MvConfig& c, double run_s, double* max_I_crank = nullptr, double* flare = nullptr) {
    Runner r(c);
    double mI = 0, peak = 0;
    for (int i = 0; i < 1500; ++i) {
        r.tick(0.0, Ignition::Start);
        if (r.rpm() < 300) mI = std::max(mI, std::fabs(r.s.ecu.I_idle));
    }
    for (int i = 0; i < static_cast<int>(run_s / kDt); ++i) {
        r.tick(0.0, Ignition::Run);
        peak = std::max(peak, r.rpm());
    }
    if (max_I_crank) *max_I_crank = mI;
    if (flare) *flare = peak;
    return r;
}

TEST("idle_warm procedure: start then run settles at 950 rpm, p_m 26.1 kPa; stall rule keeps I_idle 0 below 300 rpm") {
    const auto c = load();
    double mI = 0, peak = 0;
    auto r = idle_warm(c, 20.0, &mI, &peak);
    double dN = 0, dp = 0;
    const double N0 = r.rpm(), p0 = r.s.p_m;
    for (int i = 0; i < 1000; ++i) {  // validation's steady criterion: 5 rpm / 0.1 kPa over the last second
        r.tick(0.0, Ignition::Run);
        dN = std::max(dN, std::fabs(r.rpm() - N0));
        dp = std::max(dp, std::fabs(r.s.p_m - p0));
    }
    std::printf("  N %.3f rpm, p_m %.3f kPa, p_b %.3f kPa, I_idle %.4e, A_idle %.4e; drift %.3g rpm / %.3g Pa; flare %.0f rpm\n",
                r.rpm(), r.s.p_m / 1000, r.s.p_b / 1000, r.s.ecu.I_idle, r.last.ecu.A_idle, dN, dp, peak);
    CHECK(std::fabs(r.rpm() - 950) < 5 && std::fabs(r.s.p_m / 1000 - 26.1) < 0.2 && std::fabs(r.s.p_b / 1000 - 101.4) < 0.1);
    CHECK(dN < 5 && dp < 100);
    CHECK(r.s.ecu.engine_on == 1 && r.s.ecu.fuel_cut == 0 && r.last.ecu.idle_active);
    CHECK(mI == 0.0);  // rev 5: I_idle reset on every tick with N < 300 in start
}

TEST("stall rule hand-back and freeze: inactive cases other than low speed freeze I_idle") {
    const auto c = load();
    EcuState s;
    s.engine_on = 1;
    s.I_idle = 5e-6;
    EcuSwitches sw;
    auto o = ecu_tick(c.ecu, s, 0.0, Ignition::Run, 0, 250, kDt, sw);  // stall: reset, A0
    CHECK(s.I_idle == 0.0 && o.A_idle == c.ecu.A0 && !o.idle_active);
    o = ecu_tick(c.ecu, s, 0.0, Ignition::Run, 0, 300, kDt, sw);  // hand-back at 300 rpm: u = 1.49e-4 > A_max, e > 0
    CHECK(o.idle_active && o.A_idle == c.ecu.A_max && s.I_idle == 0.0);  // rev 7: anti-windup holds I at 0
    // Rev 7 anti-windup on overrun: at 1,200 rpm (e = -250) u = A0 - 5e-5 < A_min with e < 0 -> I held, A_idle = A_min.
    s.I_idle = 0.0;
    for (int i = 0; i < 1000; ++i) o = ecu_tick(c.ecu, s, 0.0, Ignition::Run, 0, 1200, kDt, sw);
    CHECK(o.idle_active && s.I_idle == 0.0 && o.A_idle == c.ecu.A_min);
    // Unsaturated (at 960 rpm u = A0 - 2e-6 is inside the band): I integrates and stays in [A_min - A0, A_max - A0].
    for (int i = 0; i < 100000; ++i) o = ecu_tick(c.ecu, s, 0.0, Ignition::Run, 0, 960, kDt, sw);
    CHECK(s.I_idle < 0 && s.I_idle >= c.ecu.A_min - c.ecu.A0 && o.A_idle >= c.ecu.A_min);
    s.I_idle = 5e-6;
    o = ecu_tick(c.ecu, s, 0.5, Ignition::Run, 0, 2000, kDt, sw);  // pedal: frozen
    CHECK(s.I_idle == 5e-6 && o.A_idle == c.ecu.A0 + 5e-6);
    o = ecu_tick(c.ecu, s, 0.0, Ignition::Off, 0, 250, kDt, sw);  // off: not the stall rule; engine_on false -> frozen
    CHECK(s.engine_on == 0 && s.fuel_cut == 1 && s.I_idle == 5e-6);
    // Stall reset wins over the frozen-PI cases (pedal pressed, dyno mode set) below 300 rpm.
    s.engine_on = 1;
    s.I_idle = 5e-6;
    o = ecu_tick(c.ecu, s, 0.5, Ignition::Run, 2, 200, kDt, sw);
    CHECK(s.I_idle == 0.0 && o.A_idle == c.ecu.A0);
    // --freeze-idle-pi holds I_idle and A_idle even below 300 rpm.
    EcuSwitches fz;
    fz.freeze_idle_pi = true;
    fz.frozen_A_idle = 3e-5;
    s.I_idle = 5e-6;
    o = ecu_tick(c.ecu, s, 0.0, Ignition::Start, 0, 100, kDt, fz);
    CHECK(s.I_idle == 5e-6 && o.A_idle == 3e-5);
    CHECK(c.ecu.stall_rpm == 300.0);
}

TEST("D3 limiter: WOT, no load: rpm cycles between 7,850 and 8,000 (+ one tick of rise)") {
    const auto c = load();
    auto r = idle_warm(c, 5.0);
    double lo = 1e9, hi = 0;
    int cuts = 0;
    std::uint8_t prev = 0;
    for (int i = 0; i < 6000; ++i) {
        r.tick(1.0, Ignition::Run);
        if (i >= 3000) {
            lo = std::min(lo, r.rpm());
            hi = std::max(hi, r.rpm());
            if (r.s.ecu.cutting && !prev) ++cuts;
        }
        prev = r.s.ecu.cutting;
    }
    std::printf("  last 3 s: %.1f .. %.1f rpm, %d cuts\n", lo, hi, cuts);
    CHECK(lo >= 7850 - 20 && hi <= 8000 + 50 && hi >= 8000 && cuts >= 3);
}

TEST("dyno constant_speed: run-up 950 -> 4,400 rpm at WOT, anti-windup, bumpless setpoint step, mode entry I := 0") {
    const auto c = load();
    auto r = idle_warm(c, 3.0);
    dyno_set_mode(r.s.dyno, DynoMode::ConstantSpeed, r.s.omega);
    dyno_set_setpoint(r.s.dyno, 4400);
    double peak = 0, I_min = 1e9, I_max = -1e9, I_runup = 0;
    double settle = -1;
    for (int i = 0; i < 4000; ++i) {
        r.tick(1.0, Ignition::Run);
        peak = std::max(peak, r.rpm());
        I_min = std::min(I_min, r.s.dyno.I);
        I_max = std::max(I_max, r.s.dyno.I);
        if (r.rpm() < 4300) I_runup = std::max(I_runup, r.s.dyno.I);
        if (std::fabs(r.rpm() - 4400) > 20) settle = -1;
        else if (settle < 0) settle = i * kDt;
    }
    std::printf("  4400: overshoot %+.1f rpm (calculator, no boost lag: +109), within 20 rpm from %.3f s, I in [%.1f, %.1f], "
                "I during run-up %.3g\n",
                peak - 4400, settle, I_min, I_max, I_runup);
    CHECK(peak - 4400 < 109 && I_min >= 0 && I_max <= 600 && I_runup == 0.0 && settle >= 0);
    const double I_before = r.s.dyno.I;
    dyno_set_setpoint(r.s.dyno, 6800);  // keep I
    CHECK(r.s.dyno.I == I_before && r.s.dyno.mode == 2);
    peak = 0;
    for (int i = 0; i < 3000; ++i) {
        r.tick(1.0, Ignition::Run);
        peak = std::max(peak, r.rpm());
    }
    std::printf("  4400 -> 6800 step: I before %.1f N m, overshoot %+.1f rpm (calculator +8.8), end %.2f rpm, T_load %.2f\n", I_before,
                peak - 6800, r.rpm(), r.last.T_load);
    CHECK(I_before > 0 && peak - 6800 < 30 && std::fabs(r.rpm() - 6800) < 1);
    dyno_set_mode(r.s.dyno, DynoMode::None, r.s.omega);
    dyno_set_mode(r.s.dyno, DynoMode::ConstantSpeed, r.s.omega);
    CHECK(r.s.dyno.I == 0.0 && r.s.dyno.setpoint == r.s.omega);  // bumpless: hold the speed at entry
    for (int i = 0; i < 500; ++i) r.tick(1.0, Ignition::Run);
    std::printf("  re-entry at 6800 rpm with no setpoint: holds %.3f rpm\n", r.rpm());
    CHECK(std::fabs(r.rpm() - 6800) < 30);
}

TEST("dyno constant_torque ramp (0.2 s, restarts only on mode entry), fan k_fan, absorb only, zero at omega = 0") {
    DynoState d;
    DynoSwitches sw;
    dyno_set_mode(d, DynoMode::ConstantTorque, 300);
    CHECK(d.setpoint == 0.0 && d.ramp == 0.0);
    dyno_set_setpoint(d, 100);
    double T = 0;
    for (int i = 0; i < 100; ++i) T = dyno_tick(d, 300, kDt, sw);
    CHECK_NEAR(T, 50.0, 1e-9);
    dyno_set_setpoint(d, 200);  // ramp kept, T = r * T_set(current)
    T = dyno_tick(d, 300, kDt, sw);
    CHECK_NEAR(T, 0.505 * 200, 1e-9);
    for (int i = 0; i < 200; ++i) T = dyno_tick(d, 300, kDt, sw);
    CHECK(T == 200.0);
    CHECK(dyno_tick(d, 0.0, kDt, sw) == 0.0);
    dyno_set_setpoint(d, -50);
    CHECK(dyno_tick(d, 300, kDt, sw) == 0.0);
    dyno_set_mode(d, DynoMode::Fan, 300);
    std::printf("  k_fan default %.6e (spec 1.846390e-3)\n", d.setpoint);
    CHECK(std::fabs(d.setpoint - 1.846390e-3) < 5e-10);
    CHECK_NEAR(dyno_tick(d, rad_s(4400), kDt, sw), 392.0, 1e-9);
    dyno_set_setpoint(d, 300);
    CHECK_NEAR(dyno_tick(d, rad_s(4400), kDt, sw), 300.0, 1e-9);
}

TEST("D6 stiffness: WOT snap from idle_warm in one tick, no load: p_m - p_b one sign once r > 0.98 (<= 1 change), no NaN") {
    const auto c = load();
    auto r = idle_warm(c, 10.0);
    bool reached = false;
    int changes = 0, sign = 0;
    for (int i = 0; i < 3000; ++i) {
        r.tick(1.0, Ignition::Run);
        CHECK(std::isfinite(r.s.p_m) && std::isfinite(r.s.p_b));
        if (!reached && r.s.p_m / r.s.p_b > 0.98) reached = true;
        if (reached) {
            const double d = r.s.p_m - r.s.p_b;
            const int sg = d > 0 ? 1 : (d < 0 ? -1 : 0);
            if (sg != 0 && sign != 0 && sg != sign) ++changes;
            if (sg != 0) sign = sg;
        }
    }
    std::printf("  r > 0.98 reached: %s, sign changes %d, end %.0f rpm\n", reached ? "yes" : "no", changes, r.rpm());
    CHECK(reached && changes <= 1);
}

VSS_TEST_MAIN
