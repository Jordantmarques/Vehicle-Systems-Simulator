// Angle events (ADR-001 §5.3): crossings found per substep, located by cubic Hermite interpolation on (theta, omega),
// window (start, end] half-open, ordered by tick fraction, then firing order, then kind order.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "vss/angle.hpp"
#include "vss/kinematics.hpp"

namespace vss {

// Kind order for ties (ADR-001 §5.3): TDC, BDC, EVO, EVC, IVO, IVC, spark.
enum class EventKind : std::uint8_t { TDC = 0, BDC = 1, EVO = 2, EVC = 3, IVO = 4, IVC = 5, Spark = 6 };
const char* event_kind_name(EventKind k);

struct EventSlot {
    int cyl = 0;
    EventKind kind = EventKind::TDC;
    double phase = 0.0;          // angle in cylinder 1's 720 deg cycle, [0, 4*pi)
    double nominal_deg = 0.0;    // (data offset + data event angle) mod 720, degrees (contract C2.12)
    int group = 0;               // slots with equal nominal_deg share a group: simultaneous by definition
    std::int64_t next = 0;       // index m of the next crossing: angle = 4*pi*m + phase (hashed state)
};

struct EventRecord {
    std::int64_t tick = 0;       // tick in which the crossing happened
    double tick_frac = 0.0;      // fraction of that tick, (0, 1]
    int cyl = 0;
    EventKind kind = EventKind::TDC;
    UnwrappedAngle angle;        // crossing angle (exact event angle)
};

// Result of an event range query on the ring.
struct EventRange {
    std::vector<EventRecord> records;   // retained records with tick in [tick_begin, tick_end)
    bool complete = true;               // false when records in the requested range were dropped from the ring
    std::int64_t dropped_through_tick = -1;  // highest tick of any dropped record (-1: nothing dropped)
};

// In-memory event ring (lead answer 4 to I1a): keeps the newest `capacity` records, oldest dropped first.
// Records are addressed by absolute sequence number seq = 0, 1, 2, ... in log order. Not part of the state hash.
class EventLog {
public:
    static constexpr std::size_t kDefaultCapacity = 1000000;

    explicit EventLog(std::size_t capacity = kDefaultCapacity) : cap_(capacity ? capacity : 1) {}
    void set_capacity(std::size_t c);  // drops the oldest records if the ring holds more than c
    std::size_t capacity() const { return cap_; }

    void push(const EventRecord& r);
    void clear();

    std::size_t size() const { return buf_.size(); }  // retained records
    bool empty() const { return buf_.empty(); }
    std::uint64_t total() const { return dropped_ + buf_.size(); }  // records ever logged since clear()
    std::uint64_t dropped() const { return dropped_; }               // seq of the oldest retained record
    // i-th retained record, oldest first (0 <= i < size()).
    const EventRecord& operator[](std::size_t i) const { return buf_[(head_ + i) % buf_.size()]; }
    const EventRecord& front() const { return (*this)[0]; }
    const EventRecord& back() const { return (*this)[size() - 1]; }
    // By absolute sequence number; nullptr if dropped or not yet logged.
    const EventRecord* at_seq(std::uint64_t seq) const;
    std::vector<EventRecord> to_vector() const;

    EventRange range(std::int64_t tick_begin, std::int64_t tick_end) const;

    class const_iterator {
    public:
        const_iterator(const EventLog* l, std::size_t i) : l_(l), i_(i) {}
        const EventRecord& operator*() const { return (*l_)[i_]; }
        const EventRecord* operator->() const { return &(*l_)[i_]; }
        const_iterator& operator++() { ++i_; return *this; }
        bool operator!=(const const_iterator& o) const { return i_ != o.i_; }
        bool operator==(const const_iterator& o) const { return i_ == o.i_; }
    private:
        const EventLog* l_;
        std::size_t i_;
    };
    const_iterator begin() const { return {this, 0}; }
    const_iterator end() const { return {this, size()}; }

private:
    std::vector<EventRecord> buf_;  // grows to cap_, then used as a ring starting at head_
    std::size_t head_ = 0;
    std::size_t cap_;
    std::uint64_t dropped_ = 0;
    std::int64_t dropped_through_tick_ = -1;
};

class EventDetector {
public:
    // Builds the 9 events per cylinder (TDC x2, BDC x2, EVO, EVC, IVO, IVC, spark) from the geometry and sets every
    // slot's next crossing strictly after theta0 (an event exactly at theta0 belongs to the previous step).
    void init(const EngineGeometry& g, const UnwrappedAngle& theta0);
    // Scans one substep [ts, te] of duration h. Appends crossings (unsorted) to out.
    void scan(const UnwrappedAngle& ts, double ws, const UnwrappedAngle& te, double we, double h, std::int64_t tick,
              int sub, int n_sub, std::vector<EventRecord>& out);
    static UnwrappedAngle slot_angle(double phase, std::int64_t m);
    std::vector<EventSlot>& slots() { return slots_; }
    const std::vector<EventSlot>& slots() const { return slots_; }

private:
    std::vector<EventSlot> slots_;
    int groups_ = 0;
    struct Located { std::int64_t m = -1; double sfrac = 0.0; bool valid = false; };
    std::vector<Located> located_;  // per group, reset every scan: each nominal angle is located once per substep
};

// Sorts one tick's events by (fraction, firing position, kind).
void sort_events(std::vector<EventRecord>& ev, const EngineGeometry& g);

}  // namespace vss
