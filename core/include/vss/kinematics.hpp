// Kinematics: pure functions of the crank angle and package geometry (ADR-001 §2, engineering spec rev 2 §3).
// No state. Shared by the core (events) and the presentation layer.
#pragma once
#include <array>
#include <string>
#include <vector>

#include "vss/angle.hpp"

namespace vss {

struct ValveTiming {
    double open_rad = 0.0;      // cycle angle of opening (0 = firing TDC)
    double duration_rad = 0.0;  // advertised duration
    double lift_max_m = 0.0;
    double open_deg = 0.0;      // the same values as read from data/ (degrees), for nominal event angles (C2.12)
    double duration_deg = 0.0;
};

enum class Stroke { Power = 0, Exhaust = 1, Intake = 2, Compression = 3 };
const char* stroke_name(Stroke s);

struct EngineGeometry {
    int cylinders = 0;
    std::vector<int> firing_order;        // cylinder numbers, e.g. 1,5,3,6,2,4
    std::vector<double> tdc_offset_rad;   // index cyl-1: firing TDC offset after cylinder 1 firing TDC
    std::vector<double> tdc_offset_deg;   // same, as read from data/ (degrees)
    std::vector<int> firing_position;     // index cyl-1: position of the cylinder in the firing order
    double crank_radius_m = 0.0;
    double rod_length_m = 0.0;
    double cam_ratio = 0.5;
    ValveTiming intake;
    ValveTiming exhaust;
    double spark_phase_rad = 0.0;         // cycle angle of the spark (720 deg - advance)
    double spark_phase_deg = 0.0;         // same, in degrees from data/
};

// Cycle angle of cylinder `cyl` (1-based) in [0, 4*pi). Exact repetition every 720 deg.
double cycle_angle(const EngineGeometry& g, const UnwrappedAngle& theta, int cyl);

// Piston pin displacement from TDC, s in [0, stroke] (spec §3.1).
double piston_position(const EngineGeometry& g, double cycle_angle_rad);
// Rod angle beta = asin(lambda_r * sin psi).
double rod_angle(const EngineGeometry& g, double cycle_angle_rad);
// ds/dt for crank speed omega.
double piston_velocity(const EngineGeometry& g, double cycle_angle_rad, double omega);
// Valve lift, provisional sin^2 profile (spec §3.4).
double valve_lift(const ValveTiming& v, double cycle_angle_rad);
Stroke stroke_of(double cycle_angle_rad);

// Camshaft angle = cam_ratio * theta, as an unwrapped angle (cam revolutions + fraction).
UnwrappedAngle cam_angle(const EngineGeometry& g, const UnwrappedAngle& theta);

struct CylinderKinematics {
    int cyl = 0;
    double cycle_angle_rad = 0.0;
    double piston_s_m = 0.0;
    double rod_angle_rad = 0.0;
    double intake_lift_m = 0.0;
    double exhaust_lift_m = 0.0;
    Stroke stroke = Stroke::Power;
};

struct KinematicsFrame {
    UnwrappedAngle theta;
    UnwrappedAngle intake_cam;
    UnwrappedAngle exhaust_cam;
    std::vector<CylinderKinematics> cylinders;  // index cyl-1
};

KinematicsFrame kinematics(const EngineGeometry& g, const UnwrappedAngle& theta);

}  // namespace vss
