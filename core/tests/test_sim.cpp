// Crank integrator with the test speed source, events, hash layout 1 and hash coverage (hooks for V-12 a, d;
// V-05 f; V-04 d). Expectations follow validation/ENG-001_cases.md; this is not validation's run.
#include <algorithm>
#include <cmath>
#include <map>

#include "test_util.hpp"
#include "vss/replay.hpp"
#include "vss_test.hpp"

using namespace vss;

static void v12a(int n_sub) {
    Sim sim;
    vss_test::load_fixture(sim);
    CHECK(sim.n_sub() == kDefaultNSub);
    static_assert(kDefaultNSub == 8, "I1a load-time n_sub is 8 (C2.9)");
    if (n_sub != kDefaultNSub) CHECK(sim.set_n_sub(n_sub));
    CHECK(sim.n_sub() == n_sub);
    vss_test::submit_tap_hold(sim);
    const double dt = sim.dt(), tau = kPrescribedTau, e = std::exp(-dt / tau);
    double w = sim.state().crank.omega, th = 0.0, max_dw = 0, max_dth = 0;
    const std::int64_t N = sim.ticks_for(10.0);
    for (std::int64_t k = 0; k < N; ++k) {
        sim.advance(1);
        const double p = sim.snapshot().accelerator;
        const double wt = kPrescribedOmegaIdle + kPrescribedGain * p;
        th = th + wt * dt + (w - wt) * tau * (1 - e);
        w = wt + (w - wt) * e;
        max_dw = std::max(max_dw, std::fabs(sim.state().crank.omega - w));
        max_dth = std::max(max_dth, std::fabs(sim.state().crank.theta.radians() - th));
    }
    std::printf("  V-12 a (n_sub %d): max |omega - ref| = %.3e rad/s, max |theta - ref| = %.3e rad over %lld ticks (travel %.1f rad)\n",
                n_sub, max_dw, max_dth, (long long)N, th);
    CHECK(max_dw <= 6.94e-3);  // validation draft 2.3 gate
    CHECK(max_dth <= 1e-3);
}

TEST("V-12 a: prescribed law under IN-TAP-HOLD vs exact per-tick solution (RK4, load-time n_sub = 8)") { v12a(8); }
TEST("V-12 a: same at --n-sub 1 (C2.9)") { v12a(1); }

TEST("V-12 a: at p = 0 from FX-PRESCRIBED omega stays exactly 94.25 rad/s") {
    Sim sim;
    vss_test::load_fixture(sim);
    bool exact = true;
    for (int i = 0; i < 5000; ++i) {
        sim.advance(1);
        exact = exact && sim.state().crank.omega == 94.25;
    }
    CHECK(exact);
}

TEST("V-05 f (core events): per cylinder 2 TDC, 2 BDC, 1 each IVO IVC EVO EVC spark in one 720 deg window") {
    Sim sim;
    vss_test::load_fixture(sim);
    // Run well past 720 deg, then count events with angle in (theta0, theta0 + 720 deg] for several start points.
    sim.advance(400);
    const auto& log = sim.event_log();
    for (double start_deg : {0.0, 37.5, 359.9, 719.99, 1000.0}) {
        const UnwrappedAngle t0 = UnwrappedAngle::from_radians(start_deg * kDeg);
        const UnwrappedAngle t1 = t0.plus(720 * kDeg);
        std::map<std::pair<int, int>, int> count;
        for (const auto& r : log)
            if (t0 < r.angle && !(t1 < r.angle)) ++count[{r.cyl, static_cast<int>(r.kind)}];
        bool ok = true;
        for (int c = 1; c <= 6; ++c)
            for (int k = 0; k <= 6; ++k) ok = ok && count[{c, k}] == (k <= 1 ? 2 : 1);
        CHECK_MSG(ok, "start %.2f deg", start_deg);
    }
    // Angles non-decreasing; ties ordered by firing position then kind.
    const auto& g = sim.geometry();
    bool order = true;
    for (size_t i = 1; i < log.size(); ++i) {
        const auto &a = log[i - 1], &b = log[i];
        if (b.angle < a.angle) order = false;
        if (a.angle == b.angle) {
            const int pa = g.firing_position[a.cyl - 1], pb = g.firing_position[b.cyl - 1];
            if (pa > pb || (pa == pb && a.kind > b.kind)) order = false;
        }
    }
    CHECK(order);
    // Known ties: cylinders 1 and 6 TDC together; IVO = EVC at 357 deg for each cylinder.
    int ivo_evc_ties = 0;
    for (size_t i = 1; i < log.size(); ++i)
        if (log[i - 1].angle == log[i].angle && log[i - 1].cyl == log[i].cyl && log[i - 1].kind == EventKind::EVC &&
            log[i].kind == EventKind::IVO)
            ++ivo_evc_ties;
    CHECK(ivo_evc_ties > 0);
    // Half-open window: the cylinder 1 TDC at theta = 0 (the start) is not reported.
    CHECK(log.front().angle.rev > 0 || log.front().angle.frac > 0);
}

TEST("V-12 d / V-04 d: hash layout 1, field coverage, exclusions") {
    Sim sim;
    vss_test::load_fixture(sim);
    CHECK(sim.hash_layout() == 1);
    CHECK(sim.snapshot().hash_layout == 1);
    vss_test::submit_tap_hold(sim);
    sim.advance(700);  // mid tap decay, nonzero pedal state
    const std::uint64_t h0 = sim.state_hash();
    // (iii) excluded: queue for ticks not yet run.
    vss_test::submit(sim, sim.tick() + 50, Channel::AcceleratorAnalog, 0.9);
    CHECK(sim.state_hash() == h0);
    // (ii) perturb each hashed field one at a time.
    const auto names = sim.hashed_field_names();
    std::printf("  %zu hashed fields (layout 1): tick, theta.rev, theta.frac, omega, ignition, 8 pedal fields, %zu events.next, rng\n",
                names.size(), names.size() - 14);
    int unchanged = 0;
    for (size_t i = 0; i < names.size(); ++i) {
        Sim s2;
        vss_test::load_fixture(s2);
        vss_test::submit_tap_hold(s2);
        s2.advance(700);
        const auto before = s2.state_hash();
        s2.perturb_hashed_field(i);
        if (s2.state_hash() == before) {
            ++unchanged;
            std::printf("  field %s did not change H\n", names[i].c_str());
        }
    }
    CHECK(unchanged == 0);
    // (i) one advance changes H.
    sim.advance(1);
    CHECK(sim.state_hash() != h0);
}

TEST("load keeps the previous package when a new one fails") {
    Sim sim;
    vss_test::load_fixture(sim);
    sim.advance(10);
    const auto h = sim.state_hash();
    const auto r = sim.load(vss_test::pkg("dup_writer"));
    CHECK(!r.ok);
    CHECK(sim.package().id == "test_prescribed");
    CHECK(sim.state_hash() == h);
}

TEST("event ring: capacity, drop order, seq addressing, range completeness; hash unaffected") {
    Sim full, small;
    vss_test::load_fixture(full);
    vss_test::load_fixture(small);
    CHECK(full.event_log().capacity() == 1000000);
    small.set_event_capacity(100);
    vss_test::submit_tap_hold(full);
    vss_test::submit_tap_hold(small);
    full.advance(3000);
    small.advance(3000);
    CHECK(full.state_hash() == small.state_hash());  // ring is not hashed and does not affect state
    const auto& F = full.event_log();
    const auto& S = small.event_log();
    CHECK(F.dropped() == 0);
    CHECK(S.size() == 100);
    CHECK(S.total() == F.total());
    CHECK(S.dropped() == F.total() - 100);
    bool same = true;
    for (std::uint64_t q = S.dropped(); q < S.total(); ++q) {
        const auto *a = S.at_seq(q), *b = F.at_seq(q);
        same = same && a && b && a->tick == b->tick && a->cyl == b->cyl && a->kind == b->kind && a->angle == b->angle;
    }
    CHECK(same);
    CHECK(S.at_seq(0) == nullptr);
    CHECK(S.at_seq(S.total()) == nullptr);
    const auto early = small.event_log(0, 1000);
    CHECK(!early.complete);
    CHECK(early.dropped_through_tick >= 0);
    const std::int64_t first_kept = S.front().tick;
    const auto late = small.event_log(first_kept + 1, 3000);
    CHECK(late.complete);
    CHECK(late.records.size() == full.event_log(first_kept + 1, 3000).records.size());
    CHECK(full.event_log(0, 1000).complete);
    small.set_event_capacity(10);  // shrink keeps the newest
    CHECK(S.size() == 10 && S.back().angle == F.back().angle);
    small.set_event_capacity(50);  // grow after wrap keeps order
    small.advance(100);
    full.advance(100);
    CHECK(S.back().angle == F.back().angle);
    bool ordered = true;
    for (size_t i = 1; i < S.size(); ++i) ordered = ordered && !(S[i].angle < S[i - 1].angle);
    CHECK(ordered);
}

VSS_TEST_MAIN
