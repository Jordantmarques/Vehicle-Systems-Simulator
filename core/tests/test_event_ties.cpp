// Contract C2.12 "Simultaneous events": events with equal nominal 720 deg angles (same double from data/ after
// mod 720) get the identical fraction and are ordered by the tie rule (firing position, then kind). Checks the
// per-cylinder EVC/IVO pair at 357 deg, which also meets the IVC (597 deg) of the cylinder 240 deg earlier in the
// cycle (a 3-way tie), and the TDC and BDC cylinder pairs (1-6, 5-2, 3-4) over full cycles,
// headless at n_sub 8 and 1, and through theta* stepping from the V-05 start phases (the case validation found).
#include <cmath>
#include <map>
#include <vector>

#include "test_util.hpp"
#include "vss/timecontrol.hpp"
#include "vss_test.hpp"

using namespace vss;

struct TieCount {
    int evc_ivo = 0, tdc_pairs = 0, bdc_pairs = 0, bad_order = 0, frac_differs = 0, near_ties = 0, other = 0;
};

// Groups consecutive records with the identical angle and checks them. Window: records with angle in (a0, a0 + cycles*720].
static TieCount check_log(const Sim& sim, const UnwrappedAngle& a0, int cycles) {
    const auto& g = sim.geometry();
    const UnwrappedAngle a1 = a0.plus(cycles * kFourPi);
    std::vector<EventRecord> v;
    for (const auto& r : sim.event_log())
        if (a0 < r.angle && !(a1 < r.angle)) v.push_back(r);
    TieCount t;
    for (size_t i = 0; i < v.size();) {
        size_t j = i + 1;
        while (j < v.size() && v[j].angle == v[i].angle) ++j;
        if (j - i == 1 && i + 1 < v.size() && std::fabs(angle_diff(v[i + 1].angle, v[i].angle)) < 1e-9) ++t.near_ties;
        if (j - i >= 2) {
            for (size_t k = i + 1; k < j; ++k) {
                const auto &a = v[k - 1], &b = v[k];
                if (a.tick != b.tick || a.tick_frac != b.tick_frac) ++t.frac_differs;
                const int pa = g.firing_position[a.cyl - 1], pb = g.firing_position[b.cyl - 1];
                if (pa > pb || (pa == pb && a.kind >= b.kind)) ++t.bad_order;
            }
            // Signatures: {IVC of cylinder y, EVC + IVO of cylinder x} (357 + off_x = 597 + off_y mod 720),
            // TDC pair, BDC pair.
            int evc = 0, ivo = 0, ivc = 0, tdc = 0, bdc = 0;
            int evc_cyl = 0, ivo_cyl = 0;
            for (size_t k = i; k < j; ++k) {
                switch (v[k].kind) {
                    case EventKind::EVC: ++evc; evc_cyl = v[k].cyl; break;
                    case EventKind::IVO: ++ivo; ivo_cyl = v[k].cyl; break;
                    case EventKind::IVC: ++ivc; break;
                    case EventKind::TDC: ++tdc; break;
                    case EventKind::BDC: ++bdc; break;
                    default: break;
                }
            }
            const size_t n = j - i;
            if (n == 3 && evc == 1 && ivo == 1 && ivc == 1 && evc_cyl == ivo_cyl) ++t.evc_ivo;
            else if (n == 2 && tdc == 2 && v[i].cyl != v[i + 1].cyl) ++t.tdc_pairs;
            else if (n == 2 && bdc == 2 && v[i].cyl != v[i + 1].cyl) ++t.bdc_pairs;
            else ++t.other;
        }
        i = j;
    }
    return t;
}

static void expect(const TieCount& t, int cycles, const char* what) {
    CHECK_MSG(t.evc_ivo == 6 * cycles, "%s: IVC + EVC/IVO triples %d, expected %d", what, t.evc_ivo, 6 * cycles);
    CHECK_MSG(t.tdc_pairs == 6 * cycles, "%s: TDC pairs %d, expected %d", what, t.tdc_pairs, 6 * cycles);
    CHECK_MSG(t.bdc_pairs == 6 * cycles, "%s: BDC pairs %d, expected %d", what, t.bdc_pairs, 6 * cycles);
    CHECK_MSG(t.bad_order == 0, "%s: %d ties out of order", what, t.bad_order);
    CHECK_MSG(t.frac_differs == 0, "%s: %d ties with different fractions", what, t.frac_differs);
    CHECK_MSG(t.near_ties == 0, "%s: %d unmerged near-ties", what, t.near_ties);
    CHECK_MSG(t.other == 0, "%s: %d unexpected tie groups", what, t.other);
}

TEST("C2.12: headless IN-TAP-HOLD, n_sub 8 and 1: ties share one fraction and follow the tie order") {
    for (int n_sub : {8, 1}) {
        Sim sim;
        vss_test::load_fixture(sim);
        CHECK(sim.set_n_sub(n_sub));
        vss_test::submit_tap_hold(sim);
        sim.advance(sim.ticks_for(10.0));
        const int cycles = static_cast<int>(sim.state().crank.theta.radians() / kFourPi) - 1;
        const auto t = check_log(sim, UnwrappedAngle{}, cycles);
        expect(t, cycles, n_sub == 8 ? "n_sub 8" : "n_sub 1");
        std::printf("  n_sub %d: %d cycles, %d EVC/IVO, %d TDC pairs, %d BDC pairs\n", n_sub, cycles, t.evc_ivo, t.tdc_pairs,
                    t.bdc_pairs);
    }
}

TEST("C2.12: V-05 theta* stepping from phi0 = 0, 37.5, 359.9, 719.99 deg, forms 1x720, 720x1, 72x10") {
    for (double phi0 : {0.0, 37.5, 359.9, 719.99}) {
        for (int form = 0; form < 3; ++form) {
            Sim sim;
            vss_test::load_fixture(sim);
            ManualClock clk;
            TimeControl tc(sim, clk);
            tc.pause();
            const double b = tc.theta_star_base().radians() + kDeg;
            double target = std::floor((b - phi0 * kDeg) / kFourPi) * kFourPi + phi0 * kDeg;
            while (target < b) target += kFourPi;
            tc.step_angle(target - tc.theta_star_base().radians());
            const UnwrappedAngle start = tc.theta_star();
            const double d = form == 0 ? 720.0 : form == 1 ? 1.0 : 10.0;
            const int n = form == 0 ? 1 : form == 1 ? 720 : 72;
            for (int i = 0; i < n; ++i) tc.step_angle(d * kDeg);
            char what[64];
            std::snprintf(what, sizeof what, "phi0 %g form %d", phi0, form);
            expect(check_log(sim, start, 1), 1, what);
        }
    }
}

VSS_TEST_MAIN
