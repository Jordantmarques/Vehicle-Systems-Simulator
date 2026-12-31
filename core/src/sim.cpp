#include "vss/sim.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <type_traits>
#include <map>

#include "vss/rk4_crank.hpp"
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
    s << ", " << VSS_BUILD_TYPE << ", test_components=" << (VSS_TEST_COMPONENTS ? "ON" : "OFF") << ", hash_layouts "
      << kHashLayoutPrescribed << "," << kHashLayoutMeanValue << ")";
    return s.str();
}

double Snapshot::signal(const std::string& name) const {
    for (const auto& [n, v] : signals)
        if (n == name) return v;
    return std::numeric_limits<double>::quiet_NaN();
}

static std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static const char* const kDynoModeNames[] = {"none", "constant_torque", "constant_speed", "fan"};

Sim::Sim() = default;

LoadResult Sim::load(const std::string& package_dir) {
    Package p;
    LoadResult r = load_package(package_dir, p);
    if (!r.ok) return r;  // previous package and state stay as they were
    MvConfig mv;
    if (p.model == EngineModel::MeanValue) {
        // The loader has already checked every id and value; these cannot fail here.
        std::vector<std::string> err;
        load_mv_params(p.params, mv.mv, err);
        load_ecu_params(p.params, mv.ecu, err);
        if (!err.empty()) {
            r.ok = false;
            r.errors = err;
            return r;
        }
    }
    pkg_ = std::move(p);
    mv_ = mv;
    loaded_ = true;
    has_pedals_ = has_dyno_ = false;
    for (const auto& c : pkg_.components) {
        has_pedals_ = has_pedals_ || c.info->name == "controls.pedals";
        has_dyno_ = has_dyno_ || c.info->name == "dyno.absorber";
    }
    lambda_max_ = pkg_.model == EngineModel::MeanValue ? mv_lambda_max(mv_.mv) : 1.0 / kPrescribedTau;
    update_n_sub();
    queue_.clear();
    events_.clear();
    st_ = SimState{};
    det_.init(pkg_.geometry, st_.crank.theta);
    fault_ = Fault::None;
    fault_tick_ = -1;
    fault_reason_.clear();
    initial_state_id_.clear();
    return r;
}

const char* Sim::lambda_max_basis() const {
    return pkg_.model == EngineModel::MeanValue
               ? "sqrt(R Tc)(A_max + A_idle,max)/V_m k_reg + eta_v,max V_d N_fault/(120 V_m), N_fault 9000 rpm (ADR-001 §5.1)"
               : "1/tau of ice.prescribed_speed@0 (tau 0.2 s, contract C2.7 §5)";
}

void Sim::update_n_sub() {
    const double n = std::ceil(lambda_max_ * dt_ / 1.0);
    n_sub_load_ = std::max(kDefaultNSub, std::isfinite(n) ? static_cast<int>(n) : kDefaultNSub);
}

bool Sim::set_n_sub(int n) {
#if VSS_TEST_COMPONENTS
    if (n < 1) return false;
    n_sub_override_ = n;
    return true;
#else
    (void)n;
    return false;
#endif
}

bool Sim::set_dt(double dt) {
    if (!(dt > 0.0) || !std::isfinite(dt)) return false;
    dt_ = dt;
    update_n_sub();
    return true;
}

bool Sim::set_test_switches(std::vector<std::string> s, std::string* error) {
    MvSwitches sw;
    for (const auto& name : s) {
        if (!VSS_TEST_COMPONENTS) {
            if (error) *error = name + " is available only in test builds (VSS_TEST_COMPONENTS=ON)";
            return false;
        }
        if (name == "--freeze-idle-pi") sw.ecu.freeze_idle_pi = true;
        else if (name == "--no-limiter") sw.ecu.no_limiter = true;
        else if (name == "--freeze-dyno-pi") sw.dyno.freeze_dyno_pi = true;
        else if (name.rfind("--inject-fault=", 0) == 0) {
            // hook 16: --inject-fault=TICK[:nonfinite|plenum_floor|overspeed] (default nonfinite)
            const std::string v = name.substr(15);
            const auto c = v.find(':');
            const std::string t = v.substr(0, c);
            try {
                size_t used = 0;
                sw.inject_fault_tick = std::stoll(t, &used);
                if (used != t.size() || sw.inject_fault_tick < 0) throw std::invalid_argument("tick");
            } catch (...) {
                if (error) *error = "--inject-fault needs TICK[:reason] with TICK >= 0 (got '" + v + "')";
                return false;
            }
            const std::string reason = c == std::string::npos ? "nonfinite" : v.substr(c + 1);
            if (reason == "nonfinite") sw.inject_fault = Fault::Nonfinite;
            else if (reason == "plenum_floor") sw.inject_fault = Fault::PlenumFloor;
            else if (reason == "overspeed") sw.inject_fault = Fault::Overspeed;
            else {
                if (error) *error = "--inject-fault reason must be nonfinite, plenum_floor or overspeed (got '" + reason + "')";
                return false;
            }
        } else {
            if (error) *error = "unknown test switch '" + name + "'";
            return false;
        }
    }
    sw.ecu.frozen_A_idle = sw_.ecu.frozen_A_idle;
    sw.dyno.frozen_T_load = sw_.dyno.frozen_T_load;
    sw_ = sw;
    test_switches_ = std::move(s);
    if (!initial_state_id_.empty()) apply_switches_to_state();
    return true;
}

// Hook 12 freezes hold the loaded fixture's values (engineering §4.4, §4.5).
void Sim::apply_switches_to_state() {
    if (pkg_.model != EngineModel::MeanValue) return;
    sw_.ecu.frozen_A_idle = std::clamp(mv_.ecu.A0 + st_.ecu.I_idle, mv_.ecu.A_min, mv_.ecu.A_max);
    DynoState d = st_.dyno;
    DynoSwitches none;
    sw_.dyno.frozen_T_load = dyno_tick(d, st_.crank.omega, 0.0, none);
}

static std::string g17(double x) {
    char b[40];
    std::snprintf(b, sizeof b, "%.17g", x);
    return b;
}

std::vector<std::string> state_check(const SimState& s, EngineModel model, const MvConfig& mv, bool guard_invariants) {
    std::vector<std::string> e;
    const bool is_mv = model == EngineModel::MeanValue;
    if (guard_invariants) {
        // 1. Non-finite: every carried double, in hash-layout order (ADR-001 §5.1 fault guard, state test).
        std::vector<std::pair<const char*, double>> carried = {{"theta.frac", s.crank.theta.frac}, {"omega", s.crank.omega}};
        if (is_mv)
            carried.insert(carried.end(), {{"p_m", s.p_m},
                                           {"p_b", s.p_b},
                                           {"ecu.I_idle", s.ecu.I_idle},
                                           {"dyno.setpoint", s.dyno.setpoint},
                                           {"dyno.integrator", s.dyno.I},
                                           {"dyno.ramp", s.dyno.ramp}});
        carried.insert(carried.end(), {{"pedals.ramp", s.pedals.ramp},
                                       {"pedals.analog_applied", s.pedals.analog_applied},
                                       {"pedals.analog_carry", s.pedals.analog_carry}});
        for (const auto& [name, v] : carried)
            if (!std::isfinite(v)) e.push_back(std::string(name) + " = " + g17(v) + " is not finite (limit: a finite value)");
        const double w = s.crank.omega;
        // 2. Clamp invariant (ADR-001 §5.1: omega is clamped at 0 at every substep end). -0.0 is accepted.
        if (std::isfinite(w) && w < 0.0) e.push_back("omega = " + g17(w) + " rad/s is below the clamp limit 0 rad/s");
        // 3. Overspeed (fault guard): the limit itself is accepted.
        if (std::isfinite(w) && w > kOverspeedOmega)
            e.push_back("omega = " + g17(w) + " rad/s is above the overspeed limit " + g17(kOverspeedOmega) +
                        " rad/s (2 pi 9000/60)");
        // 4. Plenum floor (fault guard, mean-value only): the floor itself is accepted.
        if (is_mv && std::isfinite(s.p_m) && mv.mv.p_floor > 0.0 && s.p_m < mv.mv.p_floor)
            e.push_back("p_m = " + g17(s.p_m) + " Pa is below the plenum floor " + g17(mv.mv.p_floor) +
                        " Pa (plenum_pressure_floor)");
    }
    // 5. I_idle range (R3f-L1): [A_min - A0, A_max - A0], both ends accepted.
    if (is_mv && (guard_invariants ? std::isfinite(s.ecu.I_idle) : true)) {
        const double lo = mv.ecu.A_min - mv.ecu.A0, hi = mv.ecu.A_max - mv.ecu.A0;
        if (!(s.ecu.I_idle >= lo && s.ecu.I_idle <= hi))
            e.push_back("ecu.I_idle = " + g17(s.ecu.I_idle) + " m^2 is outside [" + g17(lo) + ", " + g17(hi) +
                        "] m^2 (idle_bypass_area_min - idle_bypass_area_base, idle_bypass_area_max - idle_bypass_area_base)");
    }
    return e;
}

std::int64_t Sim::ticks_for(double seconds) const { return static_cast<std::int64_t>(std::llround(seconds / dt_)); }

bool Sim::apply_state_json(const std::string& path, const std::string& id, std::string* error,
                           bool guard_invariants) {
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
    const int layout = j["hash_layout"].get<int>();
    if (layout != hash_layout()) {
        if (error)
            *error = "state file has hash_layout " + std::to_string(layout) + ", package " + pkg_.id + " uses hash_layout " +
                     std::to_string(hash_layout());
        return false;
    }
    const bool mv = pkg_.model == EngineModel::MeanValue;
    if (mv)
        for (const char* k : {"p_m", "p_b", "ecu", "dyno"})
            if (!j.contains(k)) {
                if (error) *error = std::string("state file for a layout-2 package lacks '") + k + "'";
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
    if (mv) {
        s.p_m = j["p_m"].get<double>();
        s.p_b = j["p_b"].get<double>();
        const auto& e = j["ecu"];
        s.ecu.I_idle = e["I_idle"].get<double>();
        s.ecu.cutting = e["limiter_cutting"].get<bool>() ? 1 : 0;
        s.ecu.fuel_cut = e["fuel_cut"].get<bool>() ? 1 : 0;
        s.ecu.engine_on = e["engine_on"].get<bool>() ? 1 : 0;
        const auto& d = j["dyno"];
        const std::string m = d["mode"].get<std::string>();
        for (std::uint8_t i = 0; i < 4; ++i)
            if (m == kDynoModeNames[i]) s.dyno.mode = i;
        s.dyno.setpoint = d["setpoint"].get<double>();
        s.dyno.I = d["integrator"].get<double>();
        s.dyno.ramp = d["ramp"].get<double>();
    }
    // Load-time state check (C2.26): after schema and layout, every failed check listed in order (as C2.21 does).
    const auto bad = state_check(s, pkg_.model, mv_, guard_invariants);
    if (!bad.empty()) {
        if (error) {
            std::string m = "state file refused by the load-time state check (C2.26):";
            for (size_t i = 0; i < bad.size(); ++i) m += (i ? "; " : " ") + bad[i];
            *error = m;
        }
        return false;
    }
    st_ = s;
    prev_crank_ = s.crank;
    det_.init(pkg_.geometry, st_.crank.theta);
    queue_.clear();
    events_.clear();
    tick_events_.clear();
    fault_ = Fault::None;
    fault_tick_ = -1;
    fault_reason_.clear();
    last_p_ = std::max(st_.pedals.analog_applied, st_.pedals.ramp);
    in_last_[0] = st_.pedals.key_raw;
    in_last_[1] = st_.pedals.analog_carry;
    in_last_[2] = st_.ignition;
    in_last_[3] = st_.dyno.mode;
    in_last_[4] = 0.0;
    initial_state_id_ = id;
    initial_hash_ = state_hash();
    apply_switches_to_state();
    refresh_outputs();
    return true;
}

void Sim::refresh_outputs() {
    out_ = MvTickOut{};
    if (pkg_.model != EngineModel::MeanValue) return;
    out_.ecu.A_idle = sw_.ecu.freeze_idle_pi ? sw_.ecu.frozen_A_idle
                                             : std::clamp(mv_.ecu.A0 + st_.ecu.I_idle, mv_.ecu.A_min, mv_.ecu.A_max);
    out_.ecu.fuel_cut = st_.ecu.fuel_cut != 0;
    out_.ecu.limiter_active = st_.ecu.cutting != 0;
    MvInputs u;
    u.alpha = last_p_;
    u.A_idle = out_.ecu.A_idle;
    u.fuel_cut = out_.ecu.fuel_cut;
    u.ignition = static_cast<Ignition>(st_.ignition);
    out_.end = mv_rhs(mv_.mv, MvState{st_.crank.omega, st_.p_m, st_.p_b}, u);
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

#if VSS_TEST_COMPONENTS
bool Sim::load_snapshot_unchecked(const std::string& state_file, std::string* error) {
    if (!loaded_) {
        if (error) *error = "no package loaded";
        return false;
    }
    return apply_state_json(state_file, "file:" + state_file, error, false);
}
#endif

json Sim::state_json(const std::string& id, const std::string& description) const {
    const auto& p = st_.pedals;
    json j = {{"format", "vss.state"},
              {"format_version", "0.2.0"},
              {"id", id},
              {"description", description},
              {"hash_layout", hash_layout()},
              {"tick", st_.tick},
              {"theta", {{"rev", st_.crank.theta.rev}, {"frac", st_.crank.theta.frac}}},
              {"omega", st_.crank.omega}};
    if (pkg_.model == EngineModel::MeanValue) {
        j["p_m"] = st_.p_m;
        j["p_b"] = st_.p_b;
        j["ecu"] = {{"I_idle", st_.ecu.I_idle},
                    {"limiter_cutting", st_.ecu.cutting != 0},
                    {"fuel_cut", st_.ecu.fuel_cut != 0},
                    {"engine_on", st_.ecu.engine_on != 0}};
        j["dyno"] = {{"mode", kDynoModeNames[st_.dyno.mode & 3]},
                     {"setpoint", st_.dyno.setpoint},
                     {"integrator", st_.dyno.I},
                     {"ramp", st_.dyno.ramp}};
    }
    j["ignition"] = st_.ignition == 0 ? "off" : st_.ignition == 1 ? "start" : "run";
    j["pedals"] = {{"key_raw", p.key_raw != 0},
                   {"key_down", p.key_down != 0},
                   {"ramp", p.ramp},
                   {"deferred_release", p.deferred_release},
                   {"analog_applied", p.analog_applied},
                   {"analog_carry", p.analog_carry},
                   {"analog_latched", p.analog_latched != 0},
                   {"key_latched", p.key_latched != 0}};
    j["rng_state"] = st_.rng;
    return j;
}

std::string Sim::submit(const InputCommand& in) {
    if (!loaded_) return "no package loaded";
    InputCommand c = in;
    if (c.value == 0.0) c.value = 0.0;  // R6 M1: -0.0 becomes +0.0, so state, recording and replay agree bitwise
    if (c.tick < st_.tick)
        return "command stamped for tick " + std::to_string(c.tick) + ", which already ran (next tick is " +
               std::to_string(st_.tick) + ")";
    if (!std::isfinite(c.value)) return std::string(channel_name(c.channel)) + " value must be finite";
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
            if (!has_dyno_) return std::string("no component consumes ") + channel_name(c.channel) + " in this package";
            if (c.value != 0.0 && c.value != 1.0 && c.value != 2.0 && c.value != 3.0)
                return "in.dyno_mode must be 0 (none), 1 (constant_torque), 2 (constant_speed) or 3 (fan)";
            break;
        case Channel::DynoSetpoint:
            if (!has_dyno_) return std::string("no component consumes ") + channel_name(c.channel) + " in this package";
            break;
        default: break;  // release_all and the recorded events
    }
    queue_[c.tick].push_back(c);
    return "";
}

std::int64_t Sim::advance(std::int64_t n) {
    std::int64_t ran = 0;
    for (; ran < n; ++ran)
        if (!tick_once()) break;
    return ran;
}

static const char* fault_reason_text(Fault f) {
    switch (f) {
        case Fault::Nonfinite: return "a state, derivative or output is not finite";
        case Fault::PlenumFloor: return "p_m below plenum_pressure_floor";
        case Fault::Overspeed: return "omega above 9000 rpm";
        default: return "";
    }
}

bool Sim::tick_once() {
    if (fault_ != Fault::None) return false;
    const std::int64_t k = st_.tick;
    std::vector<InputCommand> cmds;
    auto it = queue_.find(k);
    if (it != queue_.end()) {
        cmds = std::move(it->second);
        queue_.erase(it);
    }
    for (auto* o : observers_) o->on_commands(k, cmds);

    // One copy of the carried state per tick, for the fault guard (ADR-001 §5.1).
    const SimState saved = st_;
    const CrankState saved_prev = prev_crank_;
    const double saved_p = last_p_;
    double saved_in[5];
    std::copy(std::begin(in_last_), std::end(in_last_), saved_in);
    det_saved_.resize(det_.slots().size());
    for (size_t i = 0; i < det_saved_.size(); ++i) det_saved_[i] = det_.slots()[i].next;

    for (const auto& c : cmds)
        if (static_cast<int>(c.channel) < 5) in_last_[static_cast<int>(c.channel)] = c.value;

    // 1 pedals (component controls.pedals@1)
    const PedalTickResult pr = pedals_apply_tick(st_.pedals, st_.ignition, cmds, dt_);
    last_p_ = pr.p;

    prev_crank_ = st_.crank;
    tick_events_.clear();
    Fault fault = Fault::None;
    if (pkg_.model == EngineModel::MeanValue) {
        // Dyno commands in submission order (contract C2.18: mode entry resets the setpoint to the mode default),
        // then ecu and dyno update from the previous tick's end state, then the substeps (mv_tick).
        for (const auto& c : cmds) {
            if (c.channel == Channel::DynoMode)
                dyno_set_mode(st_.dyno, static_cast<DynoMode>(static_cast<int>(c.value)), st_.crank.omega);
            else if (c.channel == Channel::DynoSetpoint)
                dyno_set_setpoint(st_.dyno, c.value);
        }
        MvFullState fs{st_.crank.theta, st_.crank.omega, st_.p_m, st_.p_b, st_.ecu, st_.dyno};
        out_ = mv_tick(mv_, fs, last_p_, static_cast<Ignition>(st_.ignition), dt_, n_sub(), &det_, k, tick_events_, sw_);
        fault = out_.fault;
        if (fault == Fault::None) {
            st_.crank.theta = fs.theta;
            st_.crank.omega = fs.omega;
            st_.p_m = fs.p_m;
            st_.p_b = fs.p_b;
            st_.ecu = fs.ecu;
            st_.dyno = fs.dyno;
        }
    } else {
        // Engine slot: ice.prescribed_speed@0 writes omega; theta from the shared crank integrator (core.crank),
        // with the per-substep clamp (bit-identical to the I1a integrator while omega >= 0).
        const double omega_target = kPrescribedOmegaIdle + kPrescribedGain * last_p_;
        // Guard on every RHS evaluation, every substep end and the tick end (ADR §5.1, C2.22): nonfinite, overspeed.
        std::array<double, 1> x{st_.crank.omega};
        const bool ok = rk4_crank_tick<1>(
            x, st_.crank.theta,
            [omega_target, &fault](const std::array<double, 1>& y, std::array<double, 1>& d, double) {
                fault = state_fault(y[0], 0.0, 0.0, 0.0);
                if (fault != Fault::None) return false;
                d[0] = (omega_target - y[0]) / kPrescribedTau;
                return true;
            },
            [](double) {},
            [&fault](const std::array<double, 1>& y) {
                fault = state_fault(y[0], 0.0, 0.0, 0.0);
                return fault == Fault::None;
            },
            dt_, n_sub(), &det_, k, tick_events_);
        if (ok) {
            st_.crank.omega = x[0];
            if (!std::isfinite(st_.crank.theta.frac)) fault = Fault::Nonfinite;
            else fault = state_fault(st_.crank.omega, 0.0, 0.0, 0.0);
        }
        if (k == sw_.inject_fault_tick) fault = sw_.inject_fault;
    }

    if (fault != Fault::None) {
        st_ = saved;
        prev_crank_ = saved_prev;
        last_p_ = saved_p;
        std::copy(std::begin(saved_in), std::end(saved_in), in_last_);
        for (size_t i = 0; i < det_saved_.size(); ++i) det_.slots()[i].next = det_saved_[i];
        tick_events_.clear();
        fault_ = fault;
        fault_tick_ = k;
        fault_reason_ =
            k == sw_.inject_fault_tick ? std::string("injected by test hook 16 (--inject-fault)") : fault_reason_text(fault);
        refresh_outputs();
        out_.fault = fault;
        for (auto* o : observers_) o->on_fault(k, fault, fault_reason_);
        return false;
    }

    // core.events: per-tick ordering (fraction, firing order, kind)
    sort_events(tick_events_, pkg_.geometry);
    for (const auto& r : tick_events_) events_.push(r);

    ++st_.tick;
    for (auto* o : observers_) o->on_tick_end(k);
    return true;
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
    s.hash_layout = hash_layout();
    s.fault = fault_;
    s.events = tick_events_;

    enum Id {
        InKey, InAcc, InIgn, InDynoMode, InDynoSet, Rate, Paused, ThetaStar, Behind, Tick, Time, FaultSig, Theta, Events,
        DrvAcc, DrvIgn, Omega, Pm, Pb, Mdot, TurboF, TurboR, Tind, Tfric, Tpump, Tstart, Tbrake, Pbrake, Wind, Wfric,
        Wpump, Wload, Wstart, Wclamp, EcuArea, EcuCut, EcuLim, EcuIdle, DynoT, VehSpeed, Unknown
    };
    static const std::map<std::string, Id> ids = {
        {"in.key_w", InKey}, {"in.accelerator_analog", InAcc}, {"in.ignition", InIgn}, {"in.dyno_mode", InDynoMode},
        {"in.dyno_setpoint", InDynoSet}, {"sim.rate", Rate}, {"sim.paused", Paused}, {"sim.theta_star", ThetaStar},
        {"sim.behind_realtime", Behind}, {"sim.tick", Tick}, {"sim.time", Time}, {"sim.fault", FaultSig},
        {"engine.theta", Theta}, {"events.*", Events}, {"driver.accelerator", DrvAcc}, {"driver.ignition", DrvIgn},
        {"engine.omega", Omega}, {"engine.p_manifold", Pm}, {"engine.p_boost", Pb}, {"engine.mdot_air", Mdot},
        {"engine.turbo_speed[front]", TurboF}, {"engine.turbo_speed[rear]", TurboR}, {"engine.T_indicated", Tind},
        {"engine.T_friction", Tfric}, {"engine.T_pump", Tpump}, {"engine.T_start", Tstart}, {"engine.T_brake", Tbrake},
        {"engine.P_brake", Pbrake}, {"engine.W_ind", Wind}, {"engine.W_fric", Wfric}, {"engine.W_pump", Wpump},
        {"engine.W_load", Wload}, {"engine.W_start", Wstart}, {"engine.W_clamp", Wclamp}, {"ecu.idle_area", EcuArea},
        {"ecu.fuel_cut", EcuCut}, {"ecu.limiter_active", EcuLim}, {"ecu.idle_active", EcuIdle}, {"dyno.T_load", DynoT},
        {"vehicle.speed", VehSpeed}};
    const auto& e = out_.end;
    const double turbo = pkg_.model == EngineModel::MeanValue
                             ? mv_.mv.n_turbo_max * std::sqrt(std::max(0.0, st_.p_b - mv_.mv.p_amb) / mv_.mv.dp_wg)
                             : 0.0;
    const double t_brake = e.T_ind - e.T_fric - e.T_pump;
    s.signals.reserve(pkg_.signals.size());
    for (const auto& [name, writer] : pkg_.signals) {
        auto f = ids.find(name);
        double v = std::numeric_limits<double>::quiet_NaN();
        switch (f == ids.end() ? Unknown : f->second) {
            case InKey: v = in_last_[0]; break;
            case InAcc: v = in_last_[1]; break;
            case InIgn: v = in_last_[2]; break;
            case InDynoMode: v = in_last_[3]; break;
            case InDynoSet: v = in_last_[4]; break;
            case Rate: v = 1.0; break;
            case Paused: v = 0.0; break;
            case ThetaStar: v = st_.crank.theta.radians(); break;
            case Behind: v = 0.0; break;
            case Tick: v = static_cast<double>(st_.tick); break;
            case Time: v = s.time; break;
            case FaultSig: v = static_cast<double>(fault_); break;
            case Theta: v = st_.crank.theta.radians(); break;
            case Events: v = static_cast<double>(tick_events_.size()); break;
            case DrvAcc: v = last_p_; break;
            case DrvIgn: v = st_.ignition; break;
            case Omega: v = st_.crank.omega; break;
            case Pm: v = st_.p_m; break;
            case Pb: v = st_.p_b; break;
            case Mdot: v = e.mdot_cyl; break;
            case TurboF:
            case TurboR: v = turbo; break;
            case Tind: v = e.T_ind; break;
            case Tfric: v = e.T_fric; break;
            case Tpump: v = e.T_pump; break;
            case Tstart: v = e.T_start; break;
            case Tbrake: v = t_brake; break;
            case Pbrake: v = t_brake * st_.crank.omega; break;
            case Wind: v = out_.work.ind; break;
            case Wfric: v = out_.work.fric; break;
            case Wpump: v = out_.work.pump; break;
            case Wload: v = out_.work.load; break;
            case Wstart: v = out_.work.start; break;
            case Wclamp: v = out_.work.clamp; break;
            case EcuArea: v = out_.ecu.A_idle; break;
            case EcuCut: v = out_.ecu.fuel_cut ? 1.0 : 0.0; break;
            case EcuLim: v = out_.ecu.limiter_active ? 1.0 : 0.0; break;
            case EcuIdle: v = out_.ecu.idle_active ? 1.0 : 0.0; break;
            case DynoT: v = out_.T_load; break;
            case VehSpeed: v = 0.0; break;  // vehicle.static_stub@1: the car does not move in ENG-001
            case Unknown: break;
        }
        s.signals.emplace_back(name, v);
    }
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

std::vector<std::string> Sim::hashed_field_names() const {
    std::vector<std::string> names;
    size_t ev = 0;
    const_cast<Sim*>(this)->visit_hashed([&](const char* n, auto&) {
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

json Sim::describe() const {
    json comps = json::array();
    for (size_t i = 0; i < pkg_.components.size(); ++i) {
        const auto& c = pkg_.components[i];
        comps.push_back({{"id", c.id},
                         {"type", c.type},
                         {"test_only", c.info->test_only},
                         {"speed_source", static_cast<int>(i) == pkg_.speed_source},
                         {"writes", c.info->writes},
                         {"reads", c.info->consumes}});
    }
    json sig = json::array();
    for (const auto& [n, w] : pkg_.signals) sig.push_back({{"name", n}, {"writer", w}});
    json svc = json::array();
    for (const auto& s : core_services()) svc.push_back({{"name", s.name}, {"writes", s.writes}});
    json states = json::array();
    for (const auto& [id, path] : pkg_.initial_states) states.push_back(id);
    json j = {{"core_version", VSS_CORE_VERSION},
              {"core_build_id", core_build_id()},
              {"package",
               {{"id", pkg_.id},
                {"version", pkg_.version},
                {"hash", pkg_.hash},
                {"dir", pkg_.dir},
                {"parameters", pkg_.params_path},
                {"parameters_revision", pkg_.params.revision()},
                {"capabilities", pkg_.capabilities},
                {"initial_states", states}}},
              {"engine_model", pkg_.model == EngineModel::MeanValue ? "ice.mean_value@1" : "ice.prescribed_speed@0"},
              {"components", comps},
              {"core_services", svc},
              {"signals", sig},
              {"signal_count", pkg_.signals.size()},
              {"dt", dt_},
              {"n_sub", n_sub()},
              {"n_sub_load", n_sub_load_},
              {"n_sub_source", n_sub_source()},
              {"lambda_max", lambda_max_},
              {"lambda_max_basis", lambda_max_basis()},
              {"lambda_max_dt", lambda_max_ * dt_},
              {"hash_layout", hash_layout()},
              {"hashed_fields", hashed_field_names()},
              {"test_switches", test_switches_}};
    if (pkg_.model == EngineModel::MeanValue)
        j["dyno_constants"] = {{"K_p", DynoConsts::Kp},
                               {"K_i", DynoConsts::Ki},
                               {"T_max", DynoConsts::T_max},
                               {"ramp_s", DynoConsts::ramp_s},
                               {"fan_N_ref_rpm", DynoConsts::N_ref_fan},
                               {"fan_T_ref_default", DynoConsts::T_ref_fan_default}};
    return j;
}

void Sim::remove_observer(TickObserver* o) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), o), observers_.end());
}

}  // namespace vss
