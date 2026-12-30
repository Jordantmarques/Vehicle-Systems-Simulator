// Parameter file access (data/<vehicle>.engine.params.json, read only) and geometry extraction.
#pragma once
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/kinematics.hpp"

namespace vss {

class ParamFile {
public:
    // Parses the file; returns false and fills errors on failure.
    bool load(const std::string& path, std::vector<std::string>& errors);
    bool has(const std::string& id) const { return values_.count(id) != 0; }
    const nlohmann::json& value(const std::string& id) const { return values_.at(id); }
    double number(const std::string& id) const { return values_.at(id).get<double>(); }
    const std::string& path() const { return path_; }
    const std::string& revision() const { return revision_; }

private:
    std::string path_;
    std::string revision_;
    std::map<std::string, nlohmann::json> values_;
};

// Parameter ids the kinematics library needs (ADR-001 §3 "geometry" ids, I1a subset).
const std::vector<std::string>& kinematic_param_ids();

// Builds the engine geometry. Assumes every id in kinematic_param_ids() is present
// (the loader checks first). Returns false with errors on a malformed value.
bool build_geometry(const ParamFile& p, EngineGeometry& g, std::vector<std::string>& errors);

}  // namespace vss
