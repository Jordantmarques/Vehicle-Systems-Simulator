// Engineering K1-K4 (engineering/ENG-001_engine_spec.md rev 2 §7) on the BNR34 parameter file.
#include <algorithm>
#include <cmath>

#include "vss/kinematics.hpp"
#include "vss/params.hpp"
#include "vss_test.hpp"

using namespace vss;

static EngineGeometry geometry() {
    ParamFile p;
    std::vector<std::string> err;
    if (!p.load(VSS_DATA_PARAMS, err)) throw std::runtime_error("cannot load params: " + err.front());
    EngineGeometry g;
    if (!build_geometry(p, g, err)) throw std::runtime_error("bad geometry: " + err.front());
    return g;
}

TEST("angle: normalize, compare, diff") {
    UnwrappedAngle a = UnwrappedAngle::from_radians(-0.5);
    CHECK(a.rev == -1);
    CHECK_NEAR(a.frac, kTwoPi - 0.5, 1e-15);
    UnwrappedAngle b = a.plus(1.0);
    CHECK(b.rev == 0);
    CHECK_NEAR(b.frac, 0.5, 1e-15);
    CHECK(a < b);
    CHECK_NEAR(angle_diff(b, a), 1.0, 1e-15);
    UnwrappedAngle big = UnwrappedAngle::from_parts(1000000, 1.0);
    CHECK_NEAR(angle_diff(big.plus(kFourPi), big), kFourPi, 1e-9);
    CHECK(big.plus(kFourPi).rev == 1000002);
}

TEST("K1: geometry repeats exactly at theta + 720 deg, cams +360 deg") {
    const EngineGeometry g = geometry();
    double worst = 0, worst_cam = 0;
    for (int i = 0; i < 2000; ++i) {
        const UnwrappedAngle t = UnwrappedAngle::from_parts(i % 7 - 3, (i * 0.0123456789) * 0.5);
        const UnwrappedAngle t2 = t.plus(720.0 * kDeg);
        const auto k1 = kinematics(g, t), k2 = kinematics(g, t2);
        for (int c = 0; c < g.cylinders; ++c) {
            const auto &a = k1.cylinders[static_cast<size_t>(c)], &b = k2.cylinders[static_cast<size_t>(c)];
            worst = std::max({worst, std::fabs(a.piston_s_m - b.piston_s_m), std::fabs(a.rod_angle_rad - b.rod_angle_rad),
                              std::fabs(a.intake_lift_m - b.intake_lift_m), std::fabs(a.exhaust_lift_m - b.exhaust_lift_m)});
        }
        worst_cam = std::max(worst_cam, std::fabs(angle_diff(k2.intake_cam, k1.intake_cam) - kTwoPi));
        worst_cam = std::max(worst_cam, std::fabs(angle_diff(k2.exhaust_cam, k1.exhaust_cam) - kTwoPi));
    }
    std::printf("  K1 worst geometry diff %.3g (m or rad), worst cam diff %.3g rad\n", worst, worst_cam);
    CHECK(worst <= 1e-9);
    CHECK(worst_cam <= 1e-9);
}

TEST("K2: piston position at psi = 0, 90, 180 deg") {
    const EngineGeometry g = geometry();
    CHECK_NEAR(piston_position(g, 0.0), 0.0, 1e-6);
    CHECK_NEAR(piston_position(g, 90.0 * kDeg), 0.042573, 1e-6);
    CHECK_NEAR(piston_position(g, 180.0 * kDeg), 0.073700, 1e-6);
}

TEST("K3: firing TDC order 1,5,3,6,2,4 at 120 deg; throw pairs equal") {
    const EngineGeometry g = geometry();
    // Each cylinder's firing TDC is where its cycle angle is 0: theta = offset.
    std::vector<std::pair<double, int>> tdc;
    for (int c = 1; c <= g.cylinders; ++c) tdc.push_back({g.tdc_offset_rad[static_cast<size_t>(c - 1)], c});
    std::sort(tdc.begin(), tdc.end());
    const int expected[6] = {1, 5, 3, 6, 2, 4};
    for (int i = 0; i < 6; ++i) {
        CHECK(tdc[static_cast<size_t>(i)].second == expected[i]);
        CHECK_NEAR(tdc[static_cast<size_t>(i)].first, i * 120.0 * kDeg, 1e-12);
        const UnwrappedAngle t = UnwrappedAngle::from_radians(tdc[static_cast<size_t>(i)].first);
        CHECK_NEAR(piston_position(g, std::fmod(cycle_angle(g, t, expected[i]), kTwoPi)), 0.0, 1e-12);
    }
    double worst = 0;
    for (int i = 0; i <= 7200; ++i) {
        const auto k = kinematics(g, UnwrappedAngle::from_radians(i * 0.1 * kDeg));
        auto s = [&](int c) { return k.cylinders[static_cast<size_t>(c - 1)].piston_s_m; };
        worst = std::max({worst, std::fabs(s(1) - s(6)), std::fabs(s(2) - s(5)), std::fabs(s(3) - s(4))});
    }
    std::printf("  K3 worst pair difference %.3g m\n", worst);
    CHECK(worst <= 1e-9);
}

TEST("K4: valve events of cylinder 1 (BNR34) and one opening per valve per 720 deg") {
    const EngineGeometry g = geometry();
    CHECK_NEAR(g.intake.open_rad / kDeg, 357.0, 1e-9);
    CHECK_NEAR((g.intake.open_rad + g.intake.duration_rad) / kDeg, 597.0, 1e-9);
    CHECK_NEAR(g.exhaust.open_rad / kDeg, 121.0, 1e-9);
    CHECK_NEAR(std::fmod(g.exhaust.open_rad + g.exhaust.duration_rad, kFourPi) / kDeg, 357.0, 1e-9);
    CHECK_NEAR(g.spark_phase_rad / kDeg, 700.0, 1e-9);
    // Sweep at 0.001 deg: find lift > 0 edges.
    int in_open = 0, ex_open = 0;
    double first_in = -1, last_in = -1, first_ex = -1, last_ex = -1;
    bool pin = false, pex = false;
    const int n = 720000;
    for (int i = 0; i <= n; ++i) {
        const double phi = i * 0.001 * kDeg;
        const bool oi = valve_lift(g.intake, phi) > 0, oe = valve_lift(g.exhaust, phi) > 0;
        if (oi && !pin) { ++in_open; first_in = i * 0.001; }
        if (!oi && pin) last_in = i * 0.001;
        if (oe && !pex) { ++ex_open; first_ex = i * 0.001; }
        if (!oe && pex) last_ex = i * 0.001;
        pin = oi; pex = oe;
    }
    std::printf("  K4 intake opens %.3f closes %.3f; exhaust opens %.3f closes %.3f (deg cycle)\n", first_in, last_in, first_ex,
                last_ex);
    CHECK(in_open == 1);
    CHECK(ex_open == 1);
    CHECK(std::fabs(first_in - 357.0) < 0.01);
    CHECK(std::fabs(last_in - 597.0) < 0.01);
    CHECK(std::fabs(first_ex - 121.0) < 0.01);
    CHECK(std::fabs(last_ex - 357.0) < 0.01);
}

TEST("cams turn at theta/2 (V-05 b guard)") {
    const EngineGeometry g = geometry();
    const UnwrappedAngle t0 = UnwrappedAngle::from_parts(3, 1.234);
    const UnwrappedAngle t1 = t0.plus(720.0 * kDeg);
    CHECK_NEAR(angle_diff(cam_angle(g, t1), cam_angle(g, t0)), kTwoPi, 1e-12);
    CHECK_NEAR(cam_angle(g, UnwrappedAngle::from_parts(5, 1.0)).radians(), (5 * kTwoPi + 1.0) / 2, 1e-12);
}

VSS_TEST_MAIN
