#include "vss/replay.hpp"

#include <sstream>

#include "vss/hash.hpp"

namespace vss {

using nlohmann::json;

const char* core_version() { return VSS_CORE_VERSION; }

static int major_of(const std::string& v) {
    try {
        size_t used = 0;
        const int m = std::stoi(v.substr(0, v.find('.')), &used);
        return used ? m : -1;
    } catch (...) {
        return -1;
    }
}

// Core version from the header: core_version, or the version in "vss_core X.Y.Z (...)" for older recordings.
static std::string header_core_version(const json& h) {
    if (h.contains("core_version") && h["core_version"].is_string()) return h["core_version"].get<std::string>();
    const std::string id = h.value("core_build_id", "");
    const std::string pre = "vss_core ";
    if (id.rfind(pre, 0) == 0) return id.substr(pre.size(), id.find(' ', pre.size()) - pre.size());
    return "";
}

static std::string num(double v) {
    if (v == 0.0) return "0";  // never "-0"
    std::ostringstream s;
    s.precision(17);
    s << v;
    return s.str();
}

bool Recorder::open(Sim& sim, const std::string& path, int hash_every, std::string* error) {
    close();
    out_.open(path, std::ios::binary | std::ios::trunc);
    if (!out_) {
        if (error) *error = "cannot write " + path;
        return false;
    }
    sim_ = &sim;
    hash_every_ = hash_every < 1 ? 1 : hash_every;
    json h = {{"format", "vss.replay"},
              {"format_version", kReplayFormatVersion},
              {"core_version", core_version()},
              {"core_build_id", core_build_id()},
              {"package_id", sim.package().id},
              {"package_version", sim.package().version},
              {"package_hash", sim.package().hash},
              {"hash_layout", sim.hash_layout()},
              {"dt", sim.dt()},
              {"n_sub", sim.n_sub()},
              {"n_sub_source", sim.n_sub_source()},
              {"lambda_max", sim.lambda_max()},
              {"test_switches", sim.test_switches()},
              {"initial_state_id", sim.initial_state_id()},
              {"initial_state_hash", hex64(sim.initial_state_hash())},
              {"seed", sim.seed()},
              {"start_tick", sim.tick()}};
    out_ << h.dump() << "\n";
    sim.add_observer(this);
    return true;
}

void Recorder::close() {
    if (!sim_) return;
    out_ << "{\"end_tick\":" << sim_->tick() << "}\n";
    out_.close();
    sim_->remove_observer(this);
    sim_ = nullptr;
}

void Recorder::on_commands(std::int64_t tick, const std::vector<InputCommand>& cmds) {
    for (const auto& c : cmds)
        out_ << "{\"tick\":" << tick << ",\"channel\":\"" << channel_name(c.channel) << "\",\"value\":" << num(c.value)
             << "}\n";
}

void Recorder::on_tick_end(std::int64_t tick) {
    if ((tick + 1) % hash_every_ == 0)
        out_ << "{\"tick\":" << tick << ",\"hash_layout\":" << sim_->hash_layout() << ",\"hash\":\"" << hex64(sim_->state_hash())
             << "\"}\n";
}

void Recorder::on_fault(std::int64_t tick, Fault f, const std::string& reason) {
    // H of the last accepted tick (tick - 1), so a run that faults between hash records still has its end state
    // checked on replay (ADR-001 §5.1: the last hash is that of the last accepted tick).
    if (tick > 0 && tick % hash_every_ != 0)
        out_ << "{\"tick\":" << tick - 1 << ",\"hash_layout\":" << sim_->hash_layout() << ",\"hash\":\""
             << hex64(sim_->state_hash()) << "\"}\n";
    out_ << json{{"tick", tick}, {"fault", fault_name(f)}, {"reason", reason}}.dump() << "\n";
}

bool read_replay(const std::string& path, ReplayFile& out, std::string* error) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        if (error) *error = "replay not found: " + path;
        return false;
    }
    std::string line;
    bool first = true;
    size_t n = 0;
    auto fail = [&](const std::string& m) {
        if (error) *error = m;
        return false;
    };
    while (std::getline(in, line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        json j;
        try {
            j = json::parse(line);
        } catch (const std::exception& e) {
            return fail("replay line " + std::to_string(n) + " is not JSON: " + e.what());
        }
        try {
            if (first) {
                if (j.value("format", "") != "vss.replay") return fail("not a vss.replay file");
                out.header = j;
                first = false;
                continue;
            }
            if (j.contains("end_tick")) {
                out.end_tick = j["end_tick"].get<std::int64_t>();
            } else if (j.contains("fault")) {
                if (out.fault_tick >= 0) return fail("second fault record on line " + std::to_string(n));
                out.fault_tick = j.at("tick").get<std::int64_t>();
                out.fault = j["fault"].get<std::string>();
            } else if (j.contains("hash")) {
                std::uint64_t h = 0;
                if (!parse_hex64(j["hash"].get<std::string>(), h)) return fail("bad hash on line " + std::to_string(n));
                const int layout = j.value("hash_layout", out.header.value("hash_layout", -1));
                if (layout != out.header.value("hash_layout", -1))
                    return fail("hash record on line " + std::to_string(n) + " has hash_layout " + std::to_string(layout) +
                                ", header has " + std::to_string(out.header.value("hash_layout", -1)));
                out.hashes[j["tick"].get<std::int64_t>()] = h;
            } else {
                InputCommand c;
                c.tick = j.at("tick").get<std::int64_t>();
                if (!parse_channel(j.at("channel").get<std::string>(), c.channel))
                    return fail("unknown channel on line " + std::to_string(n));
                c.value = j.at("value").get<double>();
                out.commands.push_back(c);
            }
        } catch (const std::exception& e) {
            return fail("replay line " + std::to_string(n) + ": " + e.what());
        }
    }
    if (first) return fail("empty replay");
    if (out.end_tick < 0) return fail("replay has no end_tick line (recording not closed)");
    return true;
}

std::vector<std::string> replay_compatibility(const Sim& sim, const json& h, std::vector<std::string>* warnings) {
    std::vector<std::string> e;
    const std::string fmt = h.value("format", "");
    if (fmt != "vss.replay") e.push_back("format differs: replay \"" + fmt + "\", core expects \"vss.replay\"");
    const std::string fv = h.value("format_version", "");
    if (major_of(fv) != major_of(kReplayFormatVersion))
        e.push_back("replay format major version differs: replay " + fv + ", core " + kReplayFormatVersion);
    const std::string cv = header_core_version(h);
    if (major_of(cv) < 0 || major_of(cv) != major_of(core_version()))
        e.push_back("core major version differs: replay was recorded by vss_core " + (cv.empty() ? "(unknown)" : cv) +
                    ", this is vss_core " + core_version());
    const std::string pid = h.value("package_id", "");
    if (pid != sim.package().id) e.push_back("package id differs: replay " + pid + ", loaded " + sim.package().id);
    const int layout = h.value("hash_layout", -1);
    if (layout != sim.hash_layout())
        e.push_back("hash_layout differs: replay has " + std::to_string(layout) + ", package " + sim.package().id + " uses " +
                    std::to_string(sim.hash_layout()));
    const std::string pv = h.value("package_version", "");
    if (major_of(pv) != major_of(sim.package().version))
        e.push_back("package major version differs: replay " + pv + ", loaded " + sim.package().version);
    const std::string ph = h.value("package_hash", "");
    if (ph != sim.package().hash) e.push_back("package hash differs: replay " + ph + ", loaded " + sim.package().hash);
    const std::string bid = h.value("core_build_id", "");
    if (warnings && bid != core_build_id())
        warnings->push_back("core_build_id differs (bit-identical H is only expected from the same build): replay \"" + bid +
                            "\", this \"" + core_build_id() + "\"");
    return e;
}

std::vector<std::string> prepare_replay(Sim& sim, const ReplayFile& f, std::vector<std::string>* warnings) {
    std::vector<std::string> e = replay_compatibility(sim, f.header, warnings);
    if (!e.empty()) return e;
    const double dt = f.header.value("dt", 0.001);
    if (!sim.set_dt(dt)) {
        e.push_back("replay dt " + num(dt) + " is not a valid tick length");
        return e;
    }
    sim.set_seed(f.header.value("seed", std::uint64_t{0}));
    const int n_sub = f.header.value("n_sub", kDefaultNSub);
    if (n_sub != sim.n_sub() && !sim.set_n_sub(n_sub)) {
        e.push_back("replay n_sub " + std::to_string(n_sub) + " differs from this build's " + std::to_string(sim.n_sub()) +
                    " and n_sub can only be overridden in test builds");
        return e;
    }
    std::vector<std::string> sw;
    if (f.header.contains("test_switches") && f.header["test_switches"].is_array())
        for (const auto& s : f.header["test_switches"]) sw.push_back(s.get<std::string>());
    if (!sw.empty() && !test_components_enabled()) {
        e.push_back("replay uses test switches, which only test builds accept");
        return e;
    }
    std::string swerr;
    if (!sim.set_test_switches(sw, &swerr)) {
        e.push_back("replay test switches refused: " + swerr);
        return e;
    }
    std::string err;
    if (!sim.reset(f.header.value("initial_state_id", ""), &err)) {
        e.push_back(err);
        return e;
    }
    const std::string ih = f.header.value("initial_state_hash", "");
    if (hex64(sim.initial_state_hash()) != ih)
        e.push_back("initial state hash differs: replay " + ih + ", loaded " + hex64(sim.initial_state_hash()));
    if (f.start_tick() != sim.tick())
        e.push_back("replay starts at tick " + std::to_string(f.start_tick()) + ", initial state is at tick " +
                    std::to_string(sim.tick()));
    if (!e.empty()) return e;
    for (const auto& c : f.commands) {
        const std::string r = sim.submit(c);
        if (!r.empty()) e.push_back("recorded command refused: " + r);
    }
    return e;
}

void ReplayVerifier::on_tick_end(std::int64_t tick) {
    auto it = f_.hashes.find(tick);
    if (it == f_.hashes.end()) return;
    ++c_.hashes_checked;
    const std::uint64_t h = sim_.state_hash();
    if (h != it->second) {
        if (c_.mismatches == 0)
            c_.first_mismatch = "tick " + std::to_string(tick) + ": recorded " + hex64(it->second) + ", replayed " + hex64(h) +
                                " (hash_layout " + std::to_string(sim_.hash_layout()) + ")";
        ++c_.mismatches;
    }
}

void require_hashes(ReplayResult& r) {
    if (r.ticks > 0 && r.check.hashes_checked == 0)
        r.errors.push_back("replay ran " + std::to_string(r.ticks) +
                           " ticks but checked no hash: the recording has no hash record in that range");
}

void check_fault(const Sim& sim, const ReplayFile& f, ReplayResult& r) {
    if (f.fault_tick >= 0) {
        if (!sim.faulted())
            r.errors.push_back("recorded fault " + f.fault + " at tick " + std::to_string(f.fault_tick) + " did not recur");
        else if (sim.fault_tick() != f.fault_tick || f.fault != fault_name(sim.fault()))
            r.errors.push_back("fault differs: recorded " + f.fault + " at tick " + std::to_string(f.fault_tick) +
                               ", replayed " + fault_name(sim.fault()) + " at tick " + std::to_string(sim.fault_tick()));
    } else if (sim.faulted()) {
        r.errors.push_back(std::string("replay faulted (") + fault_name(sim.fault()) + " at tick " +
                           std::to_string(sim.fault_tick()) + "), the recording has no fault");
    }
}

ReplayResult replay_headless(Sim& sim, const std::string& path) {
    ReplayResult r;
    ReplayFile f;
    std::string err;
    if (!read_replay(path, f, &err)) {
        r.errors.push_back(err);
        return r;
    }
    r.errors = prepare_replay(sim, f, &r.warnings);
    if (!r.errors.empty()) return r;
    ReplayVerifier v(sim, f);
    sim.add_observer(&v);
    // A recorded fault rejected tick end_tick: attempt it too, so the fault must recur (the attempt runs no tick).
    const std::int64_t n = sim.advance(f.end_tick - sim.tick() + (f.fault_tick >= 0 ? 1 : 0));
    sim.remove_observer(&v);
    r.check = v.check();
    r.ticks = n;
    require_hashes(r);
    check_fault(sim, f, r);
    return r;
}

}  // namespace vss
