#include "vss/events.hpp"

#include <algorithm>
#include <cmath>

namespace vss {

const char* event_kind_name(EventKind k) {
    switch (k) {
        case EventKind::TDC: return "TDC";
        case EventKind::BDC: return "BDC";
        case EventKind::EVO: return "EVO";
        case EventKind::EVC: return "EVC";
        case EventKind::IVO: return "IVO";
        case EventKind::IVC: return "IVC";
        case EventKind::Spark: return "spark";
    }
    return "?";
}

static double wrap4pi(double x) {
    double r = std::fmod(x, kFourPi);
    if (r < 0.0) r += kFourPi;
    if (r >= kFourPi) r -= kFourPi;
    return r;
}

static std::int64_t floor_div2(std::int64_t a) { return a >= 0 ? a / 2 : -((-a + 1) / 2); }

UnwrappedAngle EventDetector::slot_angle(double phase, std::int64_t m) {
    const double k = std::floor(phase / kTwoPi);  // 0 or 1
    UnwrappedAngle a;
    a.rev = 2 * m + static_cast<std::int64_t>(k);
    a.frac = phase - k * kTwoPi;
    return a;
}

static double wrap720(double d) {
    double r = std::fmod(d, 720.0);
    if (r < 0.0) r += 720.0;
    if (r >= 720.0) r -= 720.0;
    return r;
}

void EventDetector::init(const EngineGeometry& g, const UnwrappedAngle& theta0) {
    slots_.clear();
    const std::int64_t cycle = floor_div2(theta0.rev);
    const double phase0 = theta0.cycle_phase();
    std::vector<double> group_deg;  // distinct nominal angles, in order of first appearance
    for (int c = 1; c <= g.cylinders; ++c) {
        const double off = g.tdc_offset_deg[static_cast<size_t>(c - 1)];
        // Nominal angles in degrees from the data/ doubles (contract C2.12): EVC = 121 + 236 is exactly 357 = IVO.
        const struct { EventKind k; double deg; } ev[] = {
            {EventKind::TDC, 0.0},
            {EventKind::TDC, 360.0},
            {EventKind::BDC, 180.0},
            {EventKind::BDC, 540.0},
            {EventKind::EVO, g.exhaust.open_deg},
            {EventKind::EVC, g.exhaust.open_deg + g.exhaust.duration_deg},
            {EventKind::IVO, g.intake.open_deg},
            {EventKind::IVC, g.intake.open_deg + g.intake.duration_deg},
            {EventKind::Spark, g.spark_phase_deg},
        };
        for (const auto& e : ev) {
            EventSlot s;
            s.cyl = c;
            s.kind = e.k;
            s.nominal_deg = wrap720(off + e.deg);
            const auto it = std::find(group_deg.begin(), group_deg.end(), s.nominal_deg);  // exact equality, no tolerance
            s.group = static_cast<int>(it - group_deg.begin());
            if (it == group_deg.end()) group_deg.push_back(s.nominal_deg);
            s.phase = wrap4pi(s.nominal_deg * kDeg);  // one radian value per nominal angle
            s.next = s.phase > phase0 ? cycle : cycle + 1;
            slots_.push_back(s);
        }
    }
    groups_ = static_cast<int>(group_deg.size());
    located_.assign(static_cast<size_t>(groups_), Located{});
}

// Cubic Hermite position at s in [0,1] relative to the substep start.
static double hermite(double s, double h, double w0, double dtheta, double w1) {
    const double s2 = s * s, s3 = s2 * s;
    return (s3 - 2 * s2 + s) * h * w0 + (-2 * s3 + 3 * s2) * dtheta + (s3 - s2) * h * w1;
}

void EventDetector::scan(const UnwrappedAngle& ts, double ws, const UnwrappedAngle& te, double we, double h,
                         std::int64_t tick, int sub, int n_sub, std::vector<EventRecord>& out) {
    if (!(ts < te)) return;
    const double dtheta = angle_diff(te, ts);
    for (auto& l : located_) l.valid = false;
    for (auto& s : slots_) {
        for (;;) {
            const UnwrappedAngle a = slot_angle(s.phase, s.next);
            if (te < a) break;  // window (ts, te]
            // Each distinct nominal angle is located once: all its events get the identical fraction (C2.12).
            Located& l = located_[static_cast<size_t>(s.group)];
            if (!l.valid || l.m != s.next) {
                const double d = angle_diff(a, ts);
                double sfrac;
                if (d >= dtheta) {
                    sfrac = 1.0;
                } else {
                    double lo = 0.0, hi = 1.0;
                    for (int it = 0; it < 64; ++it) {
                        const double mid = 0.5 * (lo + hi);
                        if (hermite(mid, h, ws, dtheta, we) < d) lo = mid;
                        else hi = mid;
                    }
                    sfrac = hi;
                }
                l = {s.next, sfrac, true};
            }
            EventRecord r;
            r.tick = tick;
            r.tick_frac = (static_cast<double>(sub) + l.sfrac) / static_cast<double>(n_sub);
            r.cyl = s.cyl;
            r.kind = s.kind;
            r.angle = a;
            out.push_back(r);
            ++s.next;
        }
    }
}

void sort_events(std::vector<EventRecord>& ev, const EngineGeometry& g) {
    std::stable_sort(ev.begin(), ev.end(), [&](const EventRecord& a, const EventRecord& b) {
        if (a.tick != b.tick) return a.tick < b.tick;
        if (a.tick_frac != b.tick_frac) return a.tick_frac < b.tick_frac;
        const int pa = g.firing_position[static_cast<size_t>(a.cyl - 1)];
        const int pb = g.firing_position[static_cast<size_t>(b.cyl - 1)];
        if (pa != pb) return pa < pb;
        return static_cast<int>(a.kind) < static_cast<int>(b.kind);
    });
}

}  // namespace vss

namespace vss {

void EventLog::set_capacity(std::size_t c) {
    if (c == 0) c = 1;
    if (c < size()) {
        std::vector<EventRecord> keep;
        keep.reserve(c);
        for (std::size_t i = size() - c; i < size(); ++i) keep.push_back((*this)[i]);
        for (std::size_t i = 0; i < size() - c; ++i) {
            dropped_through_tick_ = std::max(dropped_through_tick_, (*this)[i].tick);
        }
        dropped_ += size() - c;
        buf_ = std::move(keep);
        head_ = 0;
    } else if (head_ != 0) {
        buf_ = to_vector();  // linearise so later growth appends in order
        head_ = 0;
    }
    cap_ = c;
}

void EventLog::push(const EventRecord& r) {
    if (buf_.size() < cap_) {
        buf_.push_back(r);
        return;
    }
    EventRecord& slot = buf_[head_];  // oldest record
    dropped_through_tick_ = std::max(dropped_through_tick_, slot.tick);
    ++dropped_;
    slot = r;
    head_ = (head_ + 1) % buf_.size();
}

void EventLog::clear() {
    buf_.clear();
    head_ = 0;
    dropped_ = 0;
    dropped_through_tick_ = -1;
}

const EventRecord* EventLog::at_seq(std::uint64_t seq) const {
    if (seq < dropped_ || seq >= total()) return nullptr;
    return &(*this)[static_cast<std::size_t>(seq - dropped_)];
}

std::vector<EventRecord> EventLog::to_vector() const {
    std::vector<EventRecord> v;
    v.reserve(size());
    for (const auto& r : *this) v.push_back(r);
    return v;
}

EventRange EventLog::range(std::int64_t b, std::int64_t e) const {
    EventRange out;
    out.dropped_through_tick = dropped_through_tick_;
    out.complete = !(dropped_ > 0 && dropped_through_tick_ >= b && b < e);
    for (const auto& r : *this)
        if (r.tick >= b && r.tick < e) out.records.push_back(r);
    return out;
}

}  // namespace vss
