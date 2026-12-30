// Unwrapped crank angle: int64 revolutions + float64 fraction in [0, 2*pi) (ADR-001 §5.2).
#pragma once
#include <cmath>
#include <compare>
#include <cstdint>

namespace vss {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTwoPi = 6.28318530717958647692;
inline constexpr double kFourPi = 12.56637061435917295384;
inline constexpr double kDeg = kPi / 180.0;

struct UnwrappedAngle {
    std::int64_t rev = 0;  // whole revolutions
    double frac = 0.0;     // [0, 2*pi)

    static UnwrappedAngle from_radians(double rad) {
        UnwrappedAngle a;
        a.add(rad);
        return a;
    }
    static UnwrappedAngle from_parts(std::int64_t rev, double frac) {
        UnwrappedAngle a{rev, 0.0};
        a.add(frac);
        return a;
    }

    // Adds d radians to the fraction and carries whole revolutions.
    void add(double d) {
        frac += d;
        normalize();
    }

    void normalize() {
        if (frac >= kTwoPi || frac < 0.0) {
            const double k = std::floor(frac / kTwoPi);
            rev += static_cast<std::int64_t>(k);
            frac -= k * kTwoPi;
        }
        // Rounding can leave frac == 2*pi or a tiny negative value.
        if (frac >= kTwoPi) { frac -= kTwoPi; ++rev; }
        if (frac < 0.0) { frac += kTwoPi; --rev; }
        if (frac >= kTwoPi) frac = 0.0;  // pathological rounding guard
    }

    UnwrappedAngle plus(double d) const {
        UnwrappedAngle a = *this;
        a.add(d);
        return a;
    }

    // Lossy for very large rev; use only for display and reporting.
    double radians() const { return static_cast<double>(rev) * kTwoPi + frac; }
    double degrees() const { return radians() / kDeg; }

    // Cycle phase of cylinder 1 in [0, 4*pi): (rev mod 2) * 2*pi + frac.
    double cycle_phase() const {
        const std::int64_t m = ((rev % 2) + 2) % 2;
        return static_cast<double>(m) * kTwoPi + frac;
    }

    friend std::weak_ordering operator<=>(const UnwrappedAngle& a, const UnwrappedAngle& b) {
        if (a.rev != b.rev) return a.rev < b.rev ? std::weak_ordering::less : std::weak_ordering::greater;
        return std::weak_order(a.frac, b.frac);
    }
    friend bool operator==(const UnwrappedAngle& a, const UnwrappedAngle& b) {
        return a.rev == b.rev && a.frac == b.frac;
    }
};

// a - b in radians, computed without forming the large absolute values.
inline double angle_diff(const UnwrappedAngle& a, const UnwrappedAngle& b) {
    return static_cast<double>(a.rev - b.rev) * kTwoPi + (a.frac - b.frac);
}

}  // namespace vss
