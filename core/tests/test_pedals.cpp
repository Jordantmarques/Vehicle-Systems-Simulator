// Input rules (contract C2.7 §3.2) through the Sim on FX-PRESCRIBED: hooks for validation V-02 a, b, c, e and
// V-03 a, b, b2, c, d, e, e2, f, h. Expectations follow validation/ENG-001_cases.md; this is not validation's run.
#include <cmath>
#include <vector>

#include "test_util.hpp"
#include "vss_test.hpp"

using namespace vss;
using vss_test::submit;

// Runs `ticks` ticks and returns p(k) for k = 0..ticks-1.
static std::vector<double> run_p(Sim& sim, std::int64_t ticks) {
    std::vector<double> p;
    for (std::int64_t i = 0; i < ticks; ++i) {
        sim.advance(1);
        p.push_back(sim.snapshot().accelerator);
    }
    return p;
}

static const double dt = 0.001, r_up = dt / 0.15, r_dn = dt / 0.10;

TEST("V-02 a: key press and release in one tick") {
    Sim sim;
    vss_test::load_fixture(sim);
    const std::int64_t k = 10;
    submit(sim, k, Channel::KeyW, 1);
    submit(sim, k, Channel::KeyW, 0);
    const auto p = run_p(sim, 40);
    CHECK_NEAR(p[k], std::min(1.0, r_up), 1e-12);
    for (int j = 1; j < 20; ++j) CHECK_NEAR(p[k + j], std::max(0.0, p[k] - j * r_dn), 1e-12);
    CHECK(p[k + 1] == 0.0);
    CHECK(p[k - 1] == 0.0);
}

TEST("V-02 b: key held 0.1 s then released") {
    Sim sim;
    vss_test::load_fixture(sim);
    const std::int64_t k = 5, n = sim.ticks_for(0.1);
    submit(sim, k, Channel::KeyW, 1);
    submit(sim, k + n, Channel::KeyW, 0);
    const auto p = run_p(sim, k + n + 100);
    double worst = 0;
    for (std::int64_t i = 0; i < n; ++i) worst = std::max(worst, std::fabs(p[k + i] - std::min(1.0, (i + 1) * r_up)));
    const double P = p[k + n - 1];
    CHECK_NEAR(P, 100.0 / 150.0, 1e-12);
    for (std::int64_t j = 0; j < 90; ++j) worst = std::max(worst, std::fabs(p[k + n + j] - std::max(0.0, P - (j + 1) * r_dn)));
    CHECK(worst <= 1e-12);
}

TEST("V-02 c: analog peak hold within a tick, last value next tick") {
    {
        Sim sim;
        vss_test::load_fixture(sim);
        submit(sim, 7, Channel::AcceleratorAnalog, 0.5);
        submit(sim, 7, Channel::AcceleratorAnalog, 0.0);
        const auto p = run_p(sim, 10);
        CHECK(p[7] == 0.5);
        CHECK(p[8] == 0.0);
    }
    {
        Sim sim;
        vss_test::load_fixture(sim);
        for (double v : {0.2, 0.7, 0.4, 0.1}) submit(sim, 7, Channel::AcceleratorAnalog, v);
        const auto p = run_p(sim, 10);
        CHECK(p[7] == 0.7);
        CHECK(p[8] == 0.1);
    }
}

TEST("V-02 e: key auto-repeat is not a new press (p and H bitwise equal)") {
    Sim a, b;
    vss_test::load_fixture(a);
    vss_test::load_fixture(b);
    const std::int64_t k = 3, rep = a.ticks_for(0.033), end = k + a.ticks_for(0.5);
    submit(a, k, Channel::KeyW, 1);
    for (std::int64_t t = k + rep; t < end; t += rep) submit(a, t, Channel::KeyW, 1);
    submit(a, end, Channel::KeyW, 0);
    submit(b, k, Channel::KeyW, 1);
    submit(b, end, Channel::KeyW, 0);
    bool same = true;
    for (int i = 0; i < 800; ++i) {
        a.advance(1);
        b.advance(1);
        same = same && a.snapshot().accelerator == b.snapshot().accelerator && a.state_hash() == b.state_hash();
    }
    CHECK(same);
}

// V-03 helpers: hold K (key), A (analog 0.6) or both from 0.5 s; release_all at k_r = N(1.5 s).
struct Holds {
    bool K, A;
};
static void holds(Sim& sim, Holds h) {
    const auto t = sim.ticks_for(0.5);
    if (h.K) submit(sim, t, Channel::KeyW, 1);
    if (h.A) submit(sim, t, Channel::AcceleratorAnalog, 0.6);
}

TEST("V-03 a: release_all with the key still down; p = 0 until a new key-down") {
    Sim sim;
    vss_test::load_fixture(sim);
    holds(sim, {true, false});
    const auto kr = sim.ticks_for(1.5);
    submit(sim, kr, Channel::ReleaseAll, 0);
    const auto p = run_p(sim, sim.ticks_for(3.0));
    CHECK(p[kr - 1] == 1.0);
    bool zero = true;
    for (auto i = kr; i < (std::int64_t)p.size(); ++i) zero = zero && p[i] == 0.0;
    CHECK(zero);
}

TEST("V-03 b, b2, f: analog latched until a value < 0.05; the re-arm value is applied") {
    {   // b
        Sim sim;
        vss_test::load_fixture(sim);
        holds(sim, {false, true});
        const auto kr = sim.ticks_for(1.5);
        submit(sim, kr, Channel::ReleaseAll, 0);
        const auto p = run_p(sim, sim.ticks_for(3.0));
        bool zero = true;
        for (auto i = kr; i < (std::int64_t)p.size(); ++i) zero = zero && p[i] == 0.0;
        CHECK(p[kr - 1] == 0.6);
        CHECK(zero);
    }
    {   // b2
        Sim sim;
        vss_test::load_fixture(sim);
        holds(sim, {false, true});
        const auto kr = sim.ticks_for(1.5);
        submit(sim, kr, Channel::ReleaseAll, 0);
        submit(sim, sim.ticks_for(1.6), Channel::AcceleratorAnalog, 0.6);
        submit(sim, sim.ticks_for(1.7), Channel::AcceleratorAnalog, 0.7);
        submit(sim, sim.ticks_for(1.8), Channel::AcceleratorAnalog, 0.04);
        submit(sim, sim.ticks_for(1.9), Channel::AcceleratorAnalog, 0.6);
        const auto p = run_p(sim, sim.ticks_for(2.5));
        bool ok = true;
        for (auto i = kr; i < sim.ticks_for(1.8); ++i) ok = ok && p[i] == 0.0;
        for (auto i = sim.ticks_for(1.8); i < sim.ticks_for(1.9); ++i) ok = ok && p[i] == 0.04;
        for (auto i = sim.ticks_for(1.9); i < (std::int64_t)p.size(); ++i) ok = ok && p[i] == 0.6;
        CHECK(ok);
    }
    {   // f
        Sim sim;
        vss_test::load_fixture(sim);
        holds(sim, {false, true});
        submit(sim, sim.ticks_for(1.5), Channel::ReleaseAll, 0);
        submit(sim, sim.ticks_for(2.5), Channel::AcceleratorAnalog, 0.04);
        submit(sim, sim.ticks_for(2.6), Channel::AcceleratorAnalog, 0.6);
        const auto p = run_p(sim, sim.ticks_for(3.0));
        bool ok = true;
        for (auto i = sim.ticks_for(1.5); i < sim.ticks_for(2.5); ++i) ok = ok && p[i] == 0.0;
        for (auto i = sim.ticks_for(2.5); i < sim.ticks_for(2.6); ++i) ok = ok && p[i] == 0.04;
        for (auto i = sim.ticks_for(2.6); i < (std::int64_t)p.size(); ++i) ok = ok && p[i] == 0.6;
        CHECK(ok);
    }
}

TEST("V-03 c, d: both sources latched; device_disconnected / focus_lost are implied release_all (C2.8)") {
    // 0: KA + release_all; 1: K + device_disconnected + release_all (duplicate is a no-op);
    // 2: K + device_disconnected alone; 3: KA + focus_lost alone.
    for (int variant = 0; variant < 4; ++variant) {
        Sim sim;
        vss_test::load_fixture(sim);
        holds(sim, {true, variant == 0 || variant == 3});
        const auto kr = sim.ticks_for(1.5);
        if (variant == 1 || variant == 2) submit(sim, kr, Channel::DeviceDisconnected, 0);
        if (variant == 3) submit(sim, kr, Channel::FocusLost, 0);
        if (variant <= 1) submit(sim, kr, Channel::ReleaseAll, 0);
        const auto p = run_p(sim, sim.ticks_for(3.0));
        bool zero = true;
        for (auto i = kr; i < (std::int64_t)p.size(); ++i) zero = zero && p[i] == 0.0;
        CHECK(zero);
    }
}

TEST("V-03 e, e2: key held through focus return stays latched; new key-down restarts ramp from 0") {
    for (int e2 = 0; e2 < 2; ++e2) {
        Sim sim;
        vss_test::load_fixture(sim);
        holds(sim, {true, false});
        submit(sim, sim.ticks_for(1.5), Channel::ReleaseAll, 0);
        submit(sim, sim.ticks_for(2.5), Channel::FocusRegained, 0);
        if (e2)
            for (auto t = sim.ticks_for(2.5); t < sim.ticks_for(3.0); t += sim.ticks_for(0.033)) submit(sim, t, Channel::KeyW, 1);
        submit(sim, sim.ticks_for(3.0), Channel::KeyW, 0);
        submit(sim, sim.ticks_for(3.2), Channel::KeyW, 1);
        const auto p = run_p(sim, sim.ticks_for(3.5));
        bool zero = true;
        for (auto i = sim.ticks_for(1.5); i < sim.ticks_for(3.2); ++i) zero = zero && p[i] == 0.0;
        CHECK(zero);
        CHECK_NEAR(p[sim.ticks_for(3.2)], r_up, 1e-12);
    }
}

TEST("V-03 h: commands around release_all inside one tick") {
    Sim sim;
    vss_test::load_fixture(sim);
    const auto kr = sim.ticks_for(1.5);
    submit(sim, kr, Channel::AcceleratorAnalog, 0.9);
    submit(sim, kr, Channel::ReleaseAll, 0);
    submit(sim, kr, Channel::AcceleratorAnalog, 0.03);
    submit(sim, kr, Channel::AcceleratorAnalog, 0.8);
    submit(sim, kr, Channel::AcceleratorAnalog, 0.5);
    submit(sim, kr, Channel::KeyW, 1);
    const auto p = run_p(sim, kr + 3);
    CHECK(p[kr] == 0.0);
    CHECK(p[kr + 1] == std::max(0.5, r_up));
}

TEST("C2.9: implied release_all takes the event's position in the tick's submission order") {
    for (Channel ev : {Channel::FocusLost, Channel::DeviceDisconnected}) {
        // Analog 0.9 before the event is discarded; a key-down after it re-arms (effect next tick);
        // a later explicit release_all in the same tick is a no-op, so the key-down is not discarded.
        Sim a, b;
        vss_test::load_fixture(a);
        vss_test::load_fixture(b);
        const std::int64_t k = 20;
        submit(a, k, Channel::AcceleratorAnalog, 0.9);
        submit(a, k, ev, 0);
        submit(a, k, Channel::KeyW, 1);
        submit(a, k, Channel::ReleaseAll, 0);
        submit(b, k, Channel::AcceleratorAnalog, 0.9);
        submit(b, k, Channel::ReleaseAll, 0);
        submit(b, k, Channel::KeyW, 1);
        const auto pa = run_p(a, k + 3), pb = run_p(b, k + 3);
        CHECK(pa[k] == 0.0);
        CHECK_NEAR(pa[k + 1], r_up, 1e-12);
        CHECK(pa == pb);
        CHECK(a.state_hash() == b.state_hash());
    }
}

TEST("V-03 h2: key only, not held before; release_all then key down in one tick re-arms (no analog masking)") {
    Sim sim;
    vss_test::load_fixture(sim);
    const auto kr = sim.ticks_for(1.5);
    submit(sim, kr, Channel::ReleaseAll, 0);
    submit(sim, kr, Channel::KeyW, 1);
    const auto p = run_p(sim, kr + 3);
    CHECK(p[kr] == 0.0);
    CHECK(p[kr + 1] == r_up);  // exactly
    CHECK(p[kr + 2] == 2 * r_up);
}

TEST("V-03 h3: key held; release_all then auto-repeat key down in one tick is not an edge") {
    Sim sim;
    vss_test::load_fixture(sim);
    holds(sim, {true, false});
    const auto kr = sim.ticks_for(1.5), up = sim.ticks_for(2.0), down = sim.ticks_for(2.2);
    submit(sim, kr, Channel::ReleaseAll, 0);
    submit(sim, kr, Channel::KeyW, 1);
    for (auto t = kr + 33; t < up; t += 33) submit(sim, t, Channel::KeyW, 1);  // further auto-repeat
    submit(sim, up, Channel::KeyW, 0);
    submit(sim, down, Channel::KeyW, 1);
    const auto p = run_p(sim, down + 3);
    bool zero = true;
    for (auto i = kr; i < down; ++i) zero = zero && p[i] == 0.0;
    CHECK(zero);
    CHECK(p[down] == r_up);
}

// p trace and H sequence for V-03 d / d2 / d3 variants.
static void run_d(int variant, std::vector<double>& p, std::vector<std::uint64_t>& H) {
    Sim sim;
    vss_test::load_fixture(sim);
    holds(sim, {true, false});
    const auto kr = sim.ticks_for(1.5);
    if (variant == 2) submit(sim, kr, Channel::FocusLost, 0);
    else submit(sim, kr, Channel::DeviceDisconnected, 0);
    if (variant == 1) submit(sim, kr, Channel::ReleaseAll, 0);
    for (int i = 0; i < 3000; ++i) {
        sim.advance(1);
        p.push_back(sim.snapshot().accelerator);
        H.push_back(sim.state_hash());
    }
}

TEST("V-03 d2, d3: device_disconnected + release_all, and focus_lost alone, are bitwise identical to d") {
    std::vector<double> pd, p2, p3;
    std::vector<std::uint64_t> hd, h2, h3;
    run_d(0, pd, hd);
    run_d(1, p2, h2);
    run_d(2, p3, h3);
    CHECK(pd[1500] == 0.0 && pd[1499] == 1.0);
    CHECK(pd == p2 && hd == h2);
    CHECK(pd == p3 && hd == h3);
}

TEST("R6 M1: -0.0 analog input is stored as +0.0 (state and H equal to a +0.0 run)") {
    Sim a, b;
    vss_test::load_fixture(a);
    vss_test::load_fixture(b);
    submit(a, 10, Channel::AcceleratorAnalog, -0.0);
    submit(b, 10, Channel::AcceleratorAnalog, 0.0);
    a.advance(20);
    b.advance(20);
    CHECK(!std::signbit(a.state().pedals.analog_applied));
    CHECK(!std::signbit(a.state().pedals.analog_carry));
    CHECK(a.state_hash() == b.state_hash());
    vss::Fnv1a64 x, y;
    x.f64(-0.0);
    y.f64(0.0);
    CHECK(x.value() == y.value());
}

TEST("submit refuses past ticks, out-of-range values and channels with no consumer") {
    Sim sim;
    vss_test::load_fixture(sim);
    sim.advance(5);
    CHECK(!sim.submit({4, Channel::KeyW, 1}).empty());
    CHECK(!sim.submit({5, Channel::AcceleratorAnalog, 1.5}).empty());
    CHECK(!sim.submit({5, Channel::DynoMode, 1}).empty());
    CHECK(sim.submit({5, Channel::AcceleratorAnalog, 1.0}).empty());
}

VSS_TEST_MAIN
