// Time control (contract C2.7 §3.1): hooks for V-04 a-c, V-05 a, c, d, h, i, j1-j3 and V-08 a-c.
// Expectations follow validation/ENG-001_cases.md; this is not validation's run.
#include <cmath>
#include <vector>

#include "test_util.hpp"
#include "vss/kinematics.hpp"
#include "vss/timecontrol.hpp"
#include "vss_test.hpp"

using namespace vss;

static bool minimal(const StepResult& r, const UnwrappedAngle& before_last_tick, bool ran) {
    // theta_core(k_end - 1) < theta* <= theta_core(k_end), or zero ticks and theta* <= theta_core.
    if (!ran) return !(r.theta_core < r.theta_star);
    return before_last_tick < r.theta_star && !(r.theta_core < r.theta_star);
}

// Calls step_angle and checks tick minimality using the sim's previous crank state.
static StepResult step(TimeControl& tc, Sim& sim, double delta, int& violations) {
    const auto r = tc.step_angle(delta);
    if (r.status == StepStatus::Ok && !minimal(r, sim.previous_crank().theta, r.ticks_run > 0)) ++violations;
    return r;
}

TEST("V-04 a, b: reads and rate changes while paused leave tick, H and events unchanged") {
    Sim sim;
    vss_test::load_fixture(sim);
    vss_test::submit_tap_hold(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    sim.advance(sim.ticks_for(2.5));
    tc.pause();
    const auto h = sim.state_hash();
    const auto k = sim.tick();
    const auto ev = sim.event_log().size();
    bool same = true;
    for (int i = 0; i < 10000; ++i) same = same && sim.snapshot().hash == h && sim.state_hash() == h;
    for (double r : {0.25, 0.1, 0.01, 0.001, 1.0}) {
        CHECK(tc.set_rate(r));
        clk.advance(1.0 / 60);
        tc.frame();
    }
    CHECK(same);
    CHECK(sim.state_hash() == h);
    CHECK(sim.tick() == k);
    CHECK(sim.event_log().size() == ev);
    CHECK(!tc.set_rate(0.5));
}

TEST("V-04 c: zero-tick step after a step-size change; queued input applies at the first tick after baseline") {
    Sim sim;
    vss_test::load_fixture(sim);
    vss_test::submit_tap_hold(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    sim.advance(sim.ticks_for(2.5));
    tc.pause();
    int viol = 0, tries = 0;
    do {
        step(tc, sim, 1.0 * kDeg, viol);
        ++tries;
    } while (!(angle_diff(sim.state().crank.theta, tc.theta_star()) > 0) && tries < 10);
    CHECK(angle_diff(sim.state().crank.theta, tc.theta_star()) > 0);
    const auto k = sim.tick();
    const auto h = sim.state_hash();
    vss_test::submit(sim, k, Channel::AcceleratorAnalog, 0.8);
    const auto star_before = tc.theta_star();
    const auto r = step(tc, sim, angle_diff(sim.state().crank.theta, tc.theta_star()) / 2, viol);
    CHECK(r.status == StepStatus::Ok);
    CHECK(r.ticks_run == 0);
    CHECK(sim.state_hash() == h);
    CHECK(sim.tick() == k);
    CHECK(!(tc.theta_star() == star_before));
    tc.resume();
    sim.advance(1);
    CHECK(sim.snapshot().accelerator == 0.8);
    CHECK(viol == 0);
}

struct CycleRun {
    std::int64_t k_end;
    std::uint64_t h;
    UnwrappedAngle star_end, star0;
    int violations;
};

// V-05 start placement then one of: (A) 1 x 720 deg, (B) 720 x 1 deg, (C) 72 x 10 deg.
static CycleRun cycle(double phi0_deg, int form) {
    Sim sim;
    vss_test::load_fixture(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    const UnwrappedAngle base = tc.theta_star_base();
    // theta_target: first unwrapped angle with phase phi0 that is >= base + 1 deg.
    const double b = base.radians() + 1.0 * kDeg;
    const double phi0 = phi0_deg * kDeg;
    double target = std::floor((b - phi0) / kFourPi) * kFourPi + phi0;
    while (target < b) target += kFourPi;
    int viol = 0;
    step(tc, sim, target - base.radians(), viol);
    CycleRun r{};
    r.star0 = tc.theta_star();
    CHECK_MSG(std::fabs(r.star0.radians() - target) / kDeg <= 1e-9, "start placement phi0=%g", phi0_deg);
    const double d = form == 0 ? 720.0 : form == 1 ? 1.0 : 10.0;
    const int n = form == 0 ? 1 : form == 1 ? 720 : 72;
    for (int i = 0; i < n; ++i) step(tc, sim, d * kDeg, viol);
    r.k_end = sim.tick();
    r.h = sim.state_hash();
    r.star_end = tc.theta_star();
    r.violations = viol;
    return r;
}

TEST("V-05 a, c, d, h, i: one cycle on theta* by 1x720, 720x1, 72x10 from four start phases") {
    const auto& dummy = cycle;  // silence unused warnings in some configs
    (void)dummy;
    Sim gsim;
    vss_test::load_fixture(gsim);
    const auto& g = gsim.geometry();
    for (double phi0 : {0.0, 37.5, 359.9, 719.99}) {
        CycleRun r[3];
        for (int f = 0; f < 3; ++f) {
            r[f] = cycle(phi0, f);
            CHECK_MSG(std::fabs(angle_diff(r[f].star_end, r[f].star0) / kDeg - 720.0) <= 1e-9, "a: phi0=%g form=%d err=%.3g deg",
                      phi0, f, angle_diff(r[f].star_end, r[f].star0) / kDeg - 720.0);
            CHECK_MSG(r[f].violations == 0, "c: phi0=%g form=%d", phi0, f);
            const auto k0 = kinematics(g, r[f].star0), k1 = kinematics(g, r[f].star_end);
            double worst = 0;
            bool strokes = true;
            for (int c = 0; c < 6; ++c) {
                const auto &a = k0.cylinders[c], &b = k1.cylinders[c];
                worst = std::max({worst, std::fabs(a.piston_s_m - b.piston_s_m), std::fabs(a.rod_angle_rad - b.rod_angle_rad) / kDeg,
                                  std::fabs(a.intake_lift_m - b.intake_lift_m), std::fabs(a.exhaust_lift_m - b.exhaust_lift_m)});
                strokes = strokes && a.stroke == b.stroke;
            }
            CHECK_MSG(worst <= 1e-9, "d: phi0=%g form=%d worst=%.3g", phi0, f, worst);
            CHECK(strokes);
            CHECK(std::fabs(angle_diff(k1.intake_cam, k0.intake_cam) / kDeg - 360.0) <= 1e-9);
        }
        CHECK_MSG(r[0].k_end == r[1].k_end && r[1].k_end == r[2].k_end, "h: k_end phi0=%g: %lld %lld %lld", phi0,
                  (long long)r[0].k_end, (long long)r[1].k_end, (long long)r[2].k_end);
        CHECK_MSG(r[0].h == r[1].h && r[1].h == r[2].h, "h: H phi0=%g", phi0);
        CHECK_MSG(std::fabs(angle_diff(r[0].star_end, r[1].star_end)) / kDeg <= 1e-9 &&
                      std::fabs(angle_diff(r[1].star_end, r[2].star_end)) / kDeg <= 1e-9,
                  "h: theta* phi0=%g", phi0);
    }
}

TEST("V-05 j1: stopped crank refuses step and advance_until_angle; nothing changes") {
    Sim sim;
    vss_test::load_fixture(sim, "prescribed_stopped");
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    const auto h = sim.state_hash();
    const auto star = tc.theta_star(), base = tc.theta_star_base();
    const auto n = tc.step_count();
    // First half: step_angle(5 deg), step_angle(10 deg), advance_until_angle(theta_c + 1 rad), all refused.
    const StepResult rs[] = {tc.step_angle(5 * kDeg), tc.step_angle(10 * kDeg),
                             tc.advance_until_angle(sim.state().crank.theta.plus(1.0))};
    for (const auto& r : rs) {
        CHECK(r.status == StepStatus::CrankStopped);
        CHECK(r.ticks_run == 0);
        CHECK(r.theta_star == star && r.theta_star_base == base && r.n == n && !r.has_delta);  // hook 3 returns
        CHECK(sim.tick() == 0);
        CHECK(sim.state_hash() == h);
    }
    CHECK(!tc.has_step_size());
    // Second half (I1a: no ignition step): resume, advance(1) until omega > 0 (at most N(1 s)), pause, step 10 deg.
    tc.resume();
    std::int64_t guard = 0;
    while (sim.state().crank.omega <= 0.0 && guard < sim.ticks_for(1.0)) {
        tc.advance(1);
        ++guard;
    }
    CHECK_MSG(sim.state().crank.omega > 0.0, "INCONCLUSIVE: omega still 0 after N(1 s)");
    tc.pause();
    const UnwrappedAngle theta_pause = sim.state().crank.theta;
    int viol = 0;
    const auto r = step(tc, sim, 10 * kDeg, viol);
    CHECK(r.status == StepStatus::Ok);
    CHECK(r.theta_star_base == theta_pause);
    CHECK(r.n == 1 && r.has_delta && r.delta == 10 * kDeg);
    CHECK(r.theta_star == theta_pause.plus(10 * kDeg));
    CHECK(viol == 0);  // rule c
}

TEST("V-05 j2, j3: not reached after N(10 s); theta* = theta_core; next step restarts from there") {
    Sim sim;
    vss_test::load_fixture(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    const auto r = tc.advance_until_angle(sim.state().crank.theta.plus(1e6));
    CHECK(r.status == StepStatus::NotReached);
    CHECK(r.ticks_run == 10000);
    CHECK(tc.theta_star() == sim.state().crank.theta);
    const auto base = sim.state().crank.theta;
    int viol = 0;
    const auto r3 = step(tc, sim, 10 * kDeg, viol);
    CHECK(r3.status == StepStatus::Ok);
    CHECK(tc.theta_star_base() == base);
    CHECK(tc.step_count() == 1);
    CHECK(std::fabs(angle_diff(tc.theta_star(), base) - 10 * kDeg) < 1e-15);
    CHECK(viol == 0);
}

TEST("C2.8: step size persists across resume/pause; pause resets base to core theta and n to 0; results carry bookkeeping") {
    Sim sim;
    vss_test::load_fixture(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    int viol = 0;
    auto r = step(tc, sim, 5 * kDeg, viol);
    r = step(tc, sim, 5 * kDeg, viol);
    CHECK(r.n == 2 && r.has_delta && r.delta == 5 * kDeg);
    CHECK(r.theta_star_base == tc.theta_star_base());
    tc.resume();
    sim.advance(37);
    tc.pause();
    CHECK(tc.step_count() == 0);
    CHECK(tc.theta_star_base() == sim.state().crank.theta);
    CHECK(tc.has_step_size() && tc.step_size() == 5 * kDeg);
    r = step(tc, sim, 5 * kDeg, viol);  // same size: no base reset beyond the pause reset
    CHECK(r.n == 1);
    CHECK(std::fabs(angle_diff(r.theta_star, r.theta_star_base) - 5 * kDeg) < 1e-15);
    r = step(tc, sim, 2 * kDeg, viol);  // new size: base := current theta*
    CHECK(r.n == 1 && r.delta == 2 * kDeg);
    CHECK(viol == 0);
}

TEST("C2.9: advance(n) while paused syncs theta* to core theta; step size kept") {
    Sim sim;
    vss_test::load_fixture(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    int viol = 0;
    step(tc, sim, 3 * kDeg, viol);
    step(tc, sim, 3 * kDeg, viol);
    tc.advance(25);
    CHECK(tc.theta_star() == sim.state().crank.theta);
    CHECK(tc.theta_star_base() == tc.theta_star());
    CHECK(tc.step_count() == 0);
    CHECK(tc.has_step_size() && tc.step_size() == 3 * kDeg);
    const auto r = step(tc, sim, 3 * kDeg, viol);
    CHECK(r.n == 1);
    CHECK(viol == 0);
}

TEST("C2.9 / C2.9a: advance_until_angle while paused: ok sets theta* = target (minimal ticks); not reached and stopped") {
    Sim sim;
    vss_test::load_fixture(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    tc.pause();
    int viol = 0;
    step(tc, sim, 4 * kDeg, viol);
    const auto target = sim.state().crank.theta.plus(100 * kDeg);
    const auto r = tc.advance_until_angle(target);
    CHECK(r.status == StepStatus::Ok);
    CHECK(tc.theta_star() == target);
    CHECK(r.theta_star == target && r.theta_star_base == target && r.n == 0);
    CHECK(r.has_delta && r.delta == 4 * kDeg);
    CHECK(minimal(r, sim.previous_crank().theta, r.ticks_run > 0));
    const auto nr = tc.advance_until_angle(sim.state().crank.theta.plus(1e6));
    CHECK(nr.status == StepStatus::NotReached);
    CHECK(tc.theta_star() == sim.state().crank.theta && tc.theta_star_base() == tc.theta_star() && tc.step_count() == 0);
    CHECK(tc.has_step_size() && tc.step_size() == 4 * kDeg);

    Sim st;
    vss_test::load_fixture(st, "prescribed_stopped");
    TimeControl ts(st, clk);
    ts.pause();
    const auto star = ts.theta_star(), base = ts.theta_star_base();
    const auto rs = ts.advance_until_angle(st.state().crank.theta.plus(1.0));
    CHECK(rs.status == StepStatus::CrankStopped);
    CHECK(ts.theta_star() == star && ts.theta_star_base() == base && ts.step_count() == 0 && st.tick() == 0);
}

TEST("V-08 a, b: synthetic 60 Hz clock at rates 1..1/1000: tick counts and H prefix of headless run") {
    // Headless reference hashes.
    Sim ref;
    vss_test::load_fixture(ref);
    vss_test::submit_tap_hold(ref);
    std::vector<std::uint64_t> H;
    for (int i = 0; i < 10001; ++i) {
        ref.advance(1);
        H.push_back(ref.state_hash());
    }
    struct HashLog : TickObserver {
        Sim* s;
        std::vector<std::uint64_t> h;
        std::vector<std::int64_t> k;
        void on_tick_end(std::int64_t t) override {
            h.push_back(s->state_hash());
            k.push_back(t);
        }
    };
    for (double rate : {1.0, 0.25, 0.1, 0.01, 0.001}) {
        Sim sim;
        vss_test::load_fixture(sim);
        vss_test::submit_tap_hold(sim);
        HashLog log;
        log.s = &sim;
        sim.add_observer(&log);
        ManualClock clk;
        TimeControl tc(sim, clk);
        CHECK(tc.set_rate(rate));
        int frames_between = 0, max_gap = 0, min_gap = 1 << 30, last_tick_frame = -1;
        for (int f = 1; f <= 600; ++f) {
            clk.set(f / 60.0);
            const int ran = tc.frame();
            if (ran > 0) {
                if (last_tick_frame >= 0) {
                    max_gap = std::max(max_gap, f - last_tick_frame);
                    min_gap = std::min(min_gap, f - last_tick_frame);
                }
                last_tick_frame = f;
            }
            ++frames_between;
        }
        const double expected = std::floor(rate * 10.0 / sim.dt());
        const auto ticks = static_cast<double>(log.k.size());
        CHECK_MSG(std::fabs(ticks - expected) <= 1, "rate %g: %g ticks, expected %g", rate, ticks, expected);
        bool contiguous = true, prefix = true;
        for (size_t i = 0; i < log.k.size(); ++i) {
            contiguous = contiguous && log.k[i] == static_cast<std::int64_t>(i);
            prefix = prefix && log.h[i] == H[i];
        }
        CHECK(contiguous);
        CHECK(prefix);
        if (rate == 0.001) CHECK_MSG(min_gap >= 59 && max_gap <= 61, "V-08 b gaps %d..%d frames", min_gap, max_gap);
        sim.remove_observer(&log);
    }
}

TEST("V-08 c: one 1.0 s frame runs at most 250 ticks and raises behind_realtime") {
    Sim sim;
    vss_test::load_fixture(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    clk.set(1.0);
    const int ran = tc.frame();
    CHECK(ran == 250);
    CHECK(tc.behind_realtime());
    CHECK(sim.dt() == 0.001);
}

TEST("display theta lies between the bracketing tick states (V-07 e headless guard)") {
    Sim sim;
    vss_test::load_fixture(sim);
    vss_test::submit_tap_hold(sim);
    ManualClock clk;
    TimeControl tc(sim, clk);
    bool ok = true;
    for (int f = 1; f <= 600; ++f) {
        clk.set(f / 61.3);
        tc.frame();
        const auto d = tc.display_theta();
        ok = ok && !(d < sim.previous_crank().theta) && !(sim.state().crank.theta < d);
    }
    CHECK(ok);
}

VSS_TEST_MAIN
