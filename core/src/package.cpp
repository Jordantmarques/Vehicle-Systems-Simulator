#include "vss/package.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "vss/controllers.hpp"
#include "vss/hash.hpp"
#include "vss/mv_engine.hpp"
#include "vss/schema.hpp"

namespace fs = std::filesystem;
using nlohmann::json;

namespace vss {

static std::vector<std::string> concat(std::vector<std::string> a, const std::vector<std::string>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

const std::vector<ComponentType>& component_types() {
    static const std::vector<ComponentType> types = {
        {"controls.pedals", 1, false, {"driver.accelerator", "driver.ignition"}, {"in.key_w", "in.accelerator_analog", "in.ignition"},
         false, {}},
        // Test speed source (contract C2.7 §5): writes omega only; theta comes from the shared crank integrator.
        {"ice.prescribed_speed", 0, true, {"engine.omega"}, {"driver.accelerator"}, true, kinematic_param_ids()},
        // ENG-001 I1b (ADR-001 §3, §4.1): the BNR34 mean-value engine and its controllers.
        {"ice.mean_value", 1, false,
         {"engine.omega", "engine.p_manifold", "engine.p_boost", "engine.mdot_air", "engine.turbo_speed[front]",
          "engine.turbo_speed[rear]", "engine.T_indicated", "engine.T_friction", "engine.T_pump", "engine.T_start",
          "engine.T_brake", "engine.P_brake", "engine.W_ind", "engine.W_fric", "engine.W_pump", "engine.W_load",
          "engine.W_start", "engine.W_clamp"},
         {"driver.accelerator", "driver.ignition", "ecu.idle_area", "ecu.fuel_cut", "dyno.T_load"}, true,
         concat(kinematic_param_ids(), mv_engine_param_ids())},
        {"ecu.basic_ice", 1, false, {"ecu.idle_area", "ecu.fuel_cut", "ecu.limiter_active", "ecu.idle_active"},
         {"driver.accelerator", "driver.ignition", "engine.omega", "engine.p_manifold"}, false, ecu_param_ids()},
        {"dyno.absorber", 1, false, {"dyno.T_load"}, {"in.dyno_mode", "in.dyno_setpoint", "engine.omega"}, false, {}},
        {"vehicle.static_stub", 1, false, {"vehicle.speed"}, {}, false, {}},
        // Negative-test type (V-14 d): claims sim.fault, which only core.sched may write; any package using it is refused.
        {"test.fault_writer", 0, true, {"sim.fault"}, {}, false, {}},
    };
    return types;
}

const std::vector<CoreService>& core_services() {
    static const std::vector<CoreService> s = {
        {"core.input", {"in.key_w", "in.accelerator_analog", "in.ignition", "in.dyno_mode", "in.dyno_setpoint"}},
        {"core.timectl", {"sim.rate", "sim.paused", "sim.theta_star", "sim.behind_realtime"}},
        {"core.sched", {"sim.tick", "sim.time", "sim.fault"}},  // sim.fault: fault guard (ADR-001 §5.1, C2.17)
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
    // Speed source (ADR-001 §2; lead ruling): crank.speed_source is a property of the component type. Exactly one
    // component must provide it, and the package's declared capability must agree with its component types.
    std::vector<const ComponentInstance*> sources;
    for (const auto& c : p.components)
        if (c.info && c.info->speed_source) sources.push_back(&c);
    const bool declared =
        std::find(p.capabilities.begin(), p.capabilities.end(), std::string(kSpeedSourceCapability)) != p.capabilities.end();
    std::string types_list;
    for (const auto& c : p.components) types_list += (types_list.empty() ? "" : ", ") + c.id + " (" + c.type + ")";
    if (declared && sources.empty())
        err.push_back(std::string("package declares capability ") + kSpeedSourceCapability +
                      ", but none of its component types provides it (components: " + types_list + ")");
    if (!declared && !sources.empty())
        err.push_back("component '" + sources.front()->id + "' (type " + sources.front()->type + ") provides " +
                      kSpeedSourceCapability + ", but the package does not declare that capability");
    if (sources.empty())
        err.push_back(std::string("no component provides ") + kSpeedSourceCapability +
                      ": core.crank needs exactly one speed source for engine.omega");
    if (sources.size() > 1) {
        std::string names;
        for (auto* c : sources) names += (names.empty() ? "" : ", ") + ("'" + c->id + "' (" + c->type + ")");
        err.push_back("more than one component provides " + std::string(kSpeedSourceCapability) + ": " + names +
                      "; exactly one is allowed");
    }
    // Contract C2.22 (R11 L-4): ecu.* and dyno.* components need ice.mean_value (a mixed set has no hash layout).
    {
        bool has_mv = false;
        std::string engine_side;
        for (const auto& c : p.components) {
            if (!c.info) continue;
            if (c.info->name == "ice.mean_value") has_mv = true;
            if (c.info->name.rfind("ecu.", 0) == 0 || c.info->name.rfind("dyno.", 0) == 0)
                engine_side += (engine_side.empty() ? "" : ", ") + ("'" + c.id + "' (" + c.type + ")");
        }
        if (!engine_side.empty() && !has_mv)
            err.push_back("component(s) " + engine_side +
                          " need an ice.mean_value component, which the package does not have (contract C2.22)");
    }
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
        // Typed parameter values for the engine model (malformed values are refused at load, not at run time).
        for (const auto& c : p.components) {
            if (!err.empty() || !c.info) break;
            if (c.info->name == "ice.mean_value") {
                MvParams mv;
                load_mv_params(p.params, mv, err);
            } else if (c.info->name == "ecu.basic_ice") {
                EcuParams ep;
                load_ecu_params(p.params, ep, err);
            }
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

    // Signal table in writer order (core services, then components); the snapshot is built from it (C2.17).
    for (const auto& sv : core_services())
        for (const auto& sig : sv.writes) p.signals.emplace_back(sig, sv.name);
    for (const auto& c : p.components)
        for (const auto& sig : c.info->writes) p.signals.emplace_back(sig, c.id);
    out = std::move(p);
    for (size_t i = 0; i < out.components.size(); ++i)
        if (out.components[i].info->speed_source) {
            out.speed_source = static_cast<int>(i);
            out.model = out.components[i].info->name == "ice.mean_value" ? EngineModel::MeanValue : EngineModel::Prescribed;
        }
    r.ok = true;
    return r;
}

}  // namespace vss
