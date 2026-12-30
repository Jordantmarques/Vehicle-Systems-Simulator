#include "vss/sim.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <type_traits>

#include <nlohmann/json.hpp>

#include "vss/schema.hpp"

namespace vss {

using nlohmann::json;

std::string core_build_id() {
    std::ostringstream s;
    s << "vss_core " << VSS_CORE_VERSION << " (";
#if defined(_MSC_FULL_VER)
    s << "MSVC " << _MSC_FULL_VER;
#else
    s << "compiler unknown";
#endif
    s << ", " << VSS_BUILD_TYPE << ", test_components=" << (VSS_TEST_COMPONENTS ? "ON" : "OFF") << ", hash_layout "
      << kHashLayout << ")";
    return s.str();
}

static std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

Sim::Sim() = default;

LoadResult Sim::load(const std::string& package_dir) {
    Package p;
    LoadResult r = load_package(package_dir, p);
    if (!r.ok) return r;  // previous package and state stay as they were
    pkg_ = std::move(p);
    loaded_ = true;
    has_pedals_ = false;
    for (const auto& c : pkg_.components) has_pedals_ = has_pedals_ || c.info->name == "controls.pedals";
    queue_.clear();
    events_.clear();
    st_ = SimState{};
    det_.init(pkg_.geometry, st_.crank.theta);
    initial_state_id_.clear();
    return r;
}

bool Sim::set_n_sub(int n) {
#if VSS_TEST_COMPONENTS
    if (n < 1) return false;
    n_sub_ = n;
    n_sub_overridden_ = n != kDefaultNSub;
    return true;
#else
    (void)n;
    return false;
#endif
}

bool Sim::set_dt(double dt) {
    if (!(dt > 0.0) || !std::isfinite(dt)) return false;
    dt_ = dt;
    return true;
}

std::int64_t Sim::ticks_for(double seconds) const { return static_cast<std::int64_t>(std::llround(seconds / dt_)); }

bool Sim::apply_state_json(const std::string& path, const std::string& id, std::string* error) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        if (error) *error = "state file not found: " + path;
        return false;
    }
    json j;
    try {
        j = json::parse(in);
    } catch (const std::exception& e) {
        if (error) *error = std::string("state file is not valid JSON: ") + e.what();
        return false;
    }
    const auto errs = validate_json(json::parse(state_schema_text()), j);
    if (!errs.empty()) {
        if (error) *error = "state file invalid: " + errs.front();
        return false;
    }
    SimState s;
    s.tick = j["tick"].get<std::int64_t>();
    s.crank.theta = UnwrappedAngle::from_parts(j["theta"]["rev"].get<std::int64_t>(), j["theta"]["frac"].get<double>());
    s.crank.omega = j["omega"].get<double>();
    const std::string ign = j.value("ignition", "run");
    s.ignition = ign == "off" ? 0 : ign == "start" ? 1 : 2;
    if (j.contains("pedals")) {
        const auto& p = j["pedals"];
        s.pedals.key_raw = p.value("key_raw", false) ? 1 : 0;
        s.pedals.key_down = p.value("key_down", false) ? 1 : 0;
        s.pedals.ramp = p.value("ramp", 0.0);
        s.pedals.deferred_release = static_cast<std::uint8_t>(p.value("deferred_release", 0));
        s.pedals.analog_applied = p.value("analog_applied", 0.0);
        s.pedals.analog_carry = p.value("analog_carry", 0.0);
        s.pedals.analog_latched = p.value("analog_latched", false) ? 1 : 0;
        s.pedals.key_latched = p.value("key_latched", false) ? 1 : 0;
    }
    s.rng = j.contains("rng_state") ? j["rng_state"].get<std::uint64_t>() : splitmix64(seed_);
    st_ = s;
    prev_crank_ = s.crank;
    det_.init(pkg_.geometry, st_.crank.theta);
    queue_.clear();
    events_.clear();
    last_p_ = std::max(st_.pedals.analog_applied, st_.pedals.ramp);
    initial_state_id_ = id;
    initial_hash_ = state_hash();
    return true;
}

bool Sim::reset(const std::string& initial_state_id, std::string* error) {
    if (!loaded_) {
        if (error) *error = "no package loaded";
        return false;
    }
    auto it = pkg_.initial_states.find(initial_state_id);
    if (it == pkg_.initial_states.end()) {
        if (error) *error = "package has no initial state '" + initial_state_id + "'";
        return false;
    }
    return apply_state_json(it->second, initial_state_id, error);
}

bool Sim::load_snapshot(const std::string& state_file, std::string* error) {
    if (!loaded_) {
        if (error) *error = "no package loaded";
        return false;
    }
    return apply_state_json(state_file, "file:" + state_file, error);
}

std::string Sim::submit(const InputCommand& in) {
    if (!loaded_) return "no package loaded";
    InputCommand c = in;
    if (c.value == 0.0) c.value = 0.0;  // R6 M1: -0.0 becomes +0.0, so state, recording and replay agree bitwise
    if (c.tick < st_.tick)
        return "command stamped for tick " + std::to_string(c.tick) + ", which already ran (next tick is " +
               std::to_string(st_.tick) + ")";
    switch (c.channel) {
        case Channel::KeyW:
            if (!has_pedals_) return "no component consumes in.key_w";
            if (c.value != 0.0 && c.value != 1.0) return "in.key_w must be 0 or 1";
            break;
        case Channel::AcceleratorAnalog:
            if (!has_pedals_) return "no component consumes in.accelerator_analog";
            if (!(c.value >= 0.0 && c.value <= 1.0)) return "in.accelerator_analog must be in [0, 1]";
            break;
        case Channel::Ignition:
            if (!has_pedals_) return "no component consumes in.ignition";
            if (c.value != 0.0 && c.value != 1.0 && c.value != 2.0) return "in.ignition must be 0 (off), 1 (start) or 2 (run)";
            break;
        case Channel::DynoMode:
        case Channel::DynoSetpoint:
            return std::string("no component consumes ") + channel_name(c.channel) + " in this package";
        default: break;  // release_all and the recorded events
    }
    queue_[c.tick].push_back(c);
    return "";
}

void Sim::advance(std::int64_t n) {
    for (std::int64_t i = 0; i < n; ++i) tick_once();
}

void Sim::tick_once() {
    const std::int64_t k = st_.tick;
    std::vector<InputCommand> cmds;
    auto it = queue_.find(k);
    if (it != queue_.end()) {
        cmds = std::move(it->second);
        queue_.erase(it);
    }
    for (auto* o : observers_) o->on_commands(k, cmds);

    // 1 pedals (component controls.pedals@1)
    const PedalTickResult pr = pedals_apply_tick(st_.pedals, st_.ignition, cmds, dt_);
    last_p_ = pr.p;

    // 4 engine slot: ice.prescribed_speed@0 writes omega; theta from the shared crank integrator.
    const double omega_target = kPrescribedOmegaIdle + kPrescribedGain * last_p_;
    auto domega = [omega_target](double w) { return (omega_target - w) / kPrescribedTau; };
    prev_crank_ = st_.crank;
    tick_events_.clear();
    crank_rk4_tick(st_.crank, domega, dt_, n_sub_, &det_, k, tick_events_);

    // core.events: per-tick ordering (fraction, firing order, kind)
    sort_events(tick_events_, pkg_.geometry);
    for (const auto& r : tick_events_) events_.push(r);

    ++st_.tick;
    for (auto* o : observers_) o->on_tick_end(k);
}

Snapshot Sim::snapshot() const {
    Snapshot s;
    s.tick = st_.tick;
    s.time = static_cast<double>(st_.tick) * dt_;
    s.theta = st_.crank.theta;
    s.omega = st_.crank.omega;
    s.rpm = st_.crank.omega * 60.0 / kTwoPi;
    s.accelerator = last_p_;
    s.key_ramp = st_.pedals.ramp;
    s.analog_applied = st_.pedals.analog_applied;
    s.ignition = st_.ignition;
    s.hash = state_hash();
    return s;
}

std::uint64_t Sim::state_hash() const {
    Fnv1a64 h;
    const_cast<Sim*>(this)->visit_hashed([&](const char*, auto& f) {
        using T = std::decay_t<decltype(f)>;
        if constexpr (std::is_same_v<T, double>) h.f64(f);
        else if constexpr (std::is_same_v<T, std::int64_t>) h.i64(f);
        else if constexpr (std::is_same_v<T, std::uint64_t>) h.u64(f);
        else if constexpr (std::is_same_v<T, std::int32_t>) h.u8(static_cast<std::uint8_t>(f));
        else h.u8(f);
    });
    return h.value();
}

std::vector<std::string> Sim::hashed_field_names() {
    std::vector<std::string> names;
    size_t ev = 0;
    visit_hashed([&](const char* n, auto&) {
        std::string s = n;
        if (s == "events.next") s += "[" + std::to_string(ev++) + "]";
        names.push_back(s);
    });
    return names;
}

void Sim::perturb_hashed_field(size_t i) {
    size_t idx = 0;
    visit_hashed([&](const char*, auto& f) {
        if (idx++ != i) return;
        using T = std::decay_t<decltype(f)>;
        if constexpr (std::is_same_v<T, double>) f = f + 1e-9 + std::fabs(f) * 1e-12;
        else if constexpr (std::is_same_v<T, std::uint8_t>) f = static_cast<std::uint8_t>(f ^ 1u);
        else f = f + 1;
    });
}


void Sim::remove_observer(TickObserver* o) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), o), observers_.end());
}

}  // namespace vss
