// Vehicle package loading: schema validation, component types, single-writer check, parameter ids, package hash.
#pragma once
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/kinematics.hpp"
#include "vss/params.hpp"

namespace vss {

// A component type: implementation name + interface major version (ADR-001 §3 "type").
struct ComponentType {
    std::string name;
    int major = 0;
    bool test_only = false;                    // @0 test types (contract C2.7 §5)
    std::vector<std::string> writes;           // signals written
    std::vector<std::string> consumes;         // signals read
    bool speed_source = false;                 // provides capability crank.speed_source: owns omega for core.crank (ADR-001 §2)
    std::vector<std::string> required_params;  // parameter ids required from the package's parameter file
};
const std::vector<ComponentType>& component_types();
inline constexpr const char* kSpeedSourceCapability = "crank.speed_source";

// The engine model a package's speed source selects (one per package).
enum class EngineModel { Prescribed, MeanValue };

// Core services and the signals they write (ADR-001 §2, §4.1).
struct CoreService {
    std::string name;
    std::vector<std::string> writes;
};
const std::vector<CoreService>& core_services();

struct ComponentInstance {
    std::string id;
    std::string type;  // as written, e.g. "ice.prescribed_speed@0"
    const ComponentType* info = nullptr;
};

struct Package {
    std::string dir;  // absolute, canonical
    std::string id, version, format_version, display_name;
    std::vector<std::string> capabilities;
    std::vector<ComponentInstance> components;
    std::map<std::string, std::string> initial_states;  // id -> absolute path
    std::string params_path;
    ParamFile params;
    EngineGeometry geometry;
    EngineModel model = EngineModel::Prescribed;
    int speed_source = -1;  // index into components
    // Signal table: name -> writer (core service name or component id), in the order core services then components.
    std::vector<std::pair<std::string, std::string>> signals;
    std::string hash;  // SHA-256 hex of the canonical package files and the parameter file
    std::vector<std::string> hashed_files;
};

struct LoadResult {
    bool ok = false;
    std::vector<std::string> errors;
};

// Policy for @0 test component types. Fixed at build time; exposed for reporting.
bool test_components_enabled();
std::string test_package_root();

// Loads and validates <dir>/vehicle.json. On failure `out` is left untouched.
LoadResult load_package(const std::string& dir, Package& out);

}  // namespace vss
