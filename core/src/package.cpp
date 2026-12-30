#include "vss/package.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "vss/hash.hpp"
#include "vss/schema.hpp"

namespace fs = std::filesystem;
using nlohmann::json;

namespace vss {

const std::vector<ComponentType>& component_types() {
    static const std::vector<ComponentType> types = {
        {"controls.pedals", 1, false, {"driver.accelerator", "driver.ignition"}, {"in.key_w", "in.accelerator_analog", "in.ignition"},
         false, {}},
        // Test speed source (contract C2.7 §5): writes omega only; theta comes from the shared crank integrator.
        {"ice.prescribed_speed", 0, true, {"engine.omega"}, {"driver.accelerator"}, true, kinematic_param_ids()},
    };
    return types;
}

const std::vector<CoreService>& core_services() {
    static const std::vector<CoreService> s = {
        {"core.input", {"in.key_w", "in.accelerator_analog", "in.ignition", "in.dyno_mode", "in.dyno_setpoint"}},
        {"core.timectl", {"sim.rate", "sim.paused", "sim.theta_star", "sim.behind_realtime"}},
        {"core.sched", {"sim.tick", "sim.time"}},
        {"core.crank", {"engine.theta"}},  // C2.10: the shared crank integrator writes theta; components write omega
        {"core.events", {"events.*"}},
        {"core.record", {}},
        {"core.snapshot", {}},
    };
    return s;
}

bool test_components_enabled() { return VSS_TEST_COMPONENTS != 0; }

std::string test_package_root() {
#if VSS_TEST_COMPONENTS
    std::error_code ec;
    return fs::weakly_canonical(fs::path(VSS_TEST_PACKAGE_ROOT), ec).generic_string();
#else
    return "";
#endif
}

static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

static bool under(const std::string& dir, const std::string& root) {
    if (root.empty()) return false;
    const std::string d = lower(dir), r = lower(root);
    return d.size() > r.size() && d.compare(0, r.size(), r) == 0 && d[r.size()] == '/';
}

static bool read_file(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

static bool parse_type(const std::string& t, std::string& name, int& major) {
    const auto at = t.rfind('@');
    if (at == std::string::npos) return false;
    name = t.substr(0, at);
    try {
        major = std::stoi(t.substr(at + 1));
    } catch (...) {
        return false;
    }
    return true;
}

LoadResult load_package(const std::string& dir_in, Package& out) {
    LoadResult r;
    auto& err = r.errors;
    std::error_code ec;
    const fs::path dir = fs::weakly_canonical(fs::path(dir_in), ec);
    const fs::path manifest_path = dir / "vehicle.json";
    std::string text;
    if (!read_file(manifest_path, text)) {
        err.push_back("package manifest not found: " + manifest_path.generic_string());
        return r;
    }
    json m;
    try {
        m = json::parse(text);
    } catch (const std::exception& e) {
        err.push_back("vehicle.json is not valid JSON: " + std::string(e.what()));
        return r;
    }
    for (auto& e : validate_json(json::parse(vehicle_schema_text()), m)) err.push_back("vehicle.json" + e);
    if (!err.empty()) return r;

    Package p;
    p.dir = dir.generic_string();
    p.id = m["id"];
    p.version = m["version"];
    p.format_version = m["format_version"];
    p.display_name = m["display_name"];
    p.capabilities = m["capabilities"].get<std::vector<std::string>>();

    // Components and test-type policy.
    const std::string root = test_package_root();
    std::set<std::string> ids;
    for (const auto& c : m["components"]) {
        ComponentInstance ci;
        ci.id = c["id"];
        ci.type = c["type"];
        if (!ids.insert(ci.id).second) err.push_back("duplicate component id '" + ci.id + "'");
        std::string name;
        int major = -1;
        if (!parse_type(ci.type, name, major)) {
            err.push_back("component '" + ci.id + "': malformed type '" + ci.type + "'");
            continue;
        }
        for (const auto& t : component_types())
            if (t.name == name && t.major == major) ci.info = &t;
        if (!ci.info) {
            bool other_major = false;
            for (const auto& t : component_types()) other_major = other_major || t.name == name;
            err.push_back("component '" + ci.id + "': " +
                          (other_major ? "unsupported interface version '" + ci.type + "'" : "unknown component type '" + ci.type + "'"));
            continue;
        }
        if (ci.info->test_only) {
            if (!test_components_enabled())
                err.push_back("component '" + ci.id + "': test-only type '" + ci.type +
                              "' is refused: this build has VSS_TEST_COMPONENTS=OFF");
            else if (!under(p.dir, root))
                err.push_back("component '" + ci.id + "': test-only type '" + ci.type + "' is refused: package " + p.dir +
                              " is not under " + root);
        }
        p.components.push_back(ci);
    }

    // Single writer per signal (ADR-001 §1 item 5, §4.1).
    std::map<std::string, std::string> writer;
    auto add_writer = [&](const std::string& sig, const std::string& who) {
        auto it = writer.find(sig);
        if (it != writer.end())
            err.push_back("signal '" + sig + "' has two writers: '" + it->second + "' and '" + who + "'");
        else
            writer[sig] = who;
    };
    for (const auto& s : core_services())
        for (const auto& sig : s.writes) add_writer(sig, s.name);
    for (const auto& c : p.components) {
        if (!c.info) continue;
        const std::string who = "component " + c.id + " (" + c.type + ")";
        for (const auto& sig : c.info->writes) add_writer(sig, who);
    }
    bool has_crank = false;
    for (const auto& c : p.components) has_crank = has_crank || (c.info && c.info->hosts_crank);
    if (!has_crank && err.empty()) err.push_back("no component supplies engine.omega to the crank integrator (core.crank)");
    for (const auto& c : p.components) {
        if (!c.info) continue;
        for (const auto& sig : c.info->consumes)
            if (!writer.count(sig)) err.push_back("component '" + c.id + "' reads '" + sig + "', which has no writer");
    }

    // Parameter file (referenced in place, ADR-001 §3 L12) and required ids.
    const fs::path params_path = fs::weakly_canonical(dir / m["parameters"].get<std::string>(), ec);
    p.params_path = params_path.generic_string();
    std::vector<std::string> perr;
    if (!p.params.load(p.params_path, perr)) {
        for (auto& e : perr) err.push_back(e);
    } else {
        for (const auto& c : p.components) {
            if (!c.info) continue;
            for (const auto& id : c.info->required_params)
                if (!p.params.has(id))
                    err.push_back("component '" + c.id + "' (type " + c.type + ") requires parameter '" + id + "', missing in " +
                                  p.params_path);
        }
        if (err.empty() && !build_geometry(p.params, p.geometry, err)) {
            // errors appended by build_geometry
        }
    }

    // Initial states: present, parsable, valid.
    for (auto it = m["initial_states"].begin(); it != m["initial_states"].end(); ++it) {
        const fs::path sp = fs::weakly_canonical(dir / it.value().get<std::string>(), ec);
        std::string st;
        if (!read_file(sp, st)) {
            err.push_back("initial state '" + it.key() + "' not found: " + sp.generic_string());
            continue;
        }
        try {
            const json sj = json::parse(st);
            for (auto& e : validate_json(json::parse(state_schema_text()), sj)) err.push_back("state '" + it.key() + "'" + e);
        } catch (const std::exception& e) {
            err.push_back("initial state '" + it.key() + "' is not valid JSON: " + e.what());
        }
        p.initial_states[it.key()] = sp.generic_string();
    }
    if (!err.empty()) return r;

    // Package hash: SHA-256 over (name, NUL, size, bytes) of vehicle.json, the parameter file and each state file
    // in id order.
    Sha256 sha;
    auto add_file = [&](const std::string& name, const std::string& path) {
        std::string bytes;
        read_file(path, bytes);
        sha.update(name);
        const unsigned char nul = 0;
        sha.update(&nul, 1);
        const std::uint64_t n = bytes.size();
        sha.update(&n, 8);
        sha.update(bytes);
        p.hashed_files.push_back(path);
    };
    add_file("vehicle.json", manifest_path.generic_string());
    add_file("parameters", p.params_path);
    for (const auto& [id, path] : p.initial_states) add_file("state:" + id, path);
    p.hash = sha.hex_digest();

    out = std::move(p);
    r.ok = true;
    return r;
}

}  // namespace vss
