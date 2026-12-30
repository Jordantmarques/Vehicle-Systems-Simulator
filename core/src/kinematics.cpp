#include "vss/kinematics.hpp"

#include <cmath>

namespace vss {

const char* stroke_name(Stroke s) {
    switch (s) {
        case Stroke::Power: return "power";
        case Stroke::Exhaust: return "exhaust";
        case Stroke::Intake: return "intake";
        case Stroke::Compression: return "compression";
    }
    return "?";
}

static double wrap4pi(double x) {
    double r = std::fmod(x, kFourPi);
    if (r < 0.0) r += kFourPi;
    if (r >= kFourPi) r -= kFourPi;
    return r;
}

double cycle_angle(const EngineGeometry& g, const UnwrappedAngle& theta, int cyl) {
    return wrap4pi(theta.cycle_phase() - g.tdc_offset_rad[static_cast<size_t>(cyl - 1)]);
}

double piston_position(const EngineGeometry& g, double phi) {
    const double r = g.crank_radius_m, l = g.rod_length_m;
    const double sp = std::sin(phi);
    const double x = r * std::cos(phi) + std::sqrt(l * l - r * r * sp * sp);
    return r + l - x;
}

double rod_angle(const EngineGeometry& g, double phi) {
    return std::asin(g.crank_radius_m / g.rod_length_m * std::sin(phi));
}

double piston_velocity(const EngineGeometry& g, double phi, double omega) {
    const double lr = g.crank_radius_m / g.rod_length_m;
    const double sp = std::sin(phi), cp = std::cos(phi);
    return g.crank_radius_m * omega * sp * (1.0 + lr * cp / std::sqrt(1.0 - lr * lr * sp * sp));
}

double valve_lift(const ValveTiming& v, double phi) {
    const double u = wrap4pi(phi - v.open_rad);
    if (u > v.duration_rad) return 0.0;
    const double s = std::sin(kPi * u / v.duration_rad);
    return v.lift_max_m * s * s;
}

Stroke stroke_of(double phi) {
    const int q = static_cast<int>(std::floor(phi / kPi));
    switch (q) {
        case 0: return Stroke::Power;
        case 1: return Stroke::Exhaust;
        case 2: return Stroke::Intake;
        default: return Stroke::Compression;
    }
}

UnwrappedAngle cam_angle(const EngineGeometry& g, const UnwrappedAngle& theta) {
    if (g.cam_ratio == 0.5) {
        // Exact: theta/2 = floor(rev/2) cam revolutions + ((rev mod 2) * 2pi + frac) / 2.
        const std::int64_t m = ((theta.rev % 2) + 2) % 2;
        const std::int64_t cam_rev = (theta.rev - m) / 2;
        return UnwrappedAngle::from_parts(cam_rev, (static_cast<double>(m) * kTwoPi + theta.frac) * 0.5);
    }
    return UnwrappedAngle::from_radians(theta.radians() * g.cam_ratio);
}

KinematicsFrame kinematics(const EngineGeometry& g, const UnwrappedAngle& theta) {
    KinematicsFrame f;
    f.theta = theta;
    f.intake_cam = cam_angle(g, theta);
    f.exhaust_cam = f.intake_cam;  // both cams turn at cam_ratio, no variable timing (spec §3.3)
    f.cylinders.resize(static_cast<size_t>(g.cylinders));
    for (int c = 1; c <= g.cylinders; ++c) {
        CylinderKinematics& k = f.cylinders[static_cast<size_t>(c - 1)];
        k.cyl = c;
        k.cycle_angle_rad = cycle_angle(g, theta, c);
        const double psi = std::fmod(k.cycle_angle_rad, kTwoPi);
        k.piston_s_m = piston_position(g, psi);
        k.rod_angle_rad = rod_angle(g, psi);
        k.intake_lift_m = valve_lift(g.intake, k.cycle_angle_rad);
        k.exhaust_lift_m = valve_lift(g.exhaust, k.cycle_angle_rad);
        k.stroke = stroke_of(k.cycle_angle_rad);
    }
    return f;
}

}  // namespace vss
