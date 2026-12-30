#include "vss/params.hpp"

#include <fstream>
#include <sstream>

namespace vss {

bool ParamFile::load(const std::string& path, std::vector<std::string>& errors) {
    path_ = path;
    values_.clear();
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        errors.push_back("parameter file not found: " + path);
        return false;
    }
    nlohmann::json j;
    try {
        j = nlohmann::json::parse(in);
    } catch (const std::exception& e) {
        errors.push_back("parameter file is not valid JSON: " + path + ": " + e.what());
        return false;
    }
    if (!j.is_object() || !j.contains("parameters") || !j["parameters"].is_array()) {
        errors.push_back("parameter file has no 'parameters' array: " + path);
        return false;
    }
    revision_ = j.value("revision", "");
    for (const auto& e : j["parameters"]) {
        if (!e.is_object() || !e.contains("id") || !e["id"].is_string() || !e.contains("value")) {
            errors.push_back("parameter entry without id or value in " + path);
            continue;
        }
        const std::string id = e["id"].get<std::string>();
        if (values_.count(id)) errors.push_back("duplicate parameter id '" + id + "' in " + path);
        values_[id] = e["value"];
    }
    return errors.empty();
}

const std::vector<std::string>& kinematic_param_ids() {
    static const std::vector<std::string> ids = {
        "cylinders",          "stroke",              "rod_length",        "firing_order",
        "firing_tdc_offsets", "cam_ratio",           "intake_open",       "intake_cam_duration",
        "intake_valve_lift",  "exhaust_open",        "exhaust_cam_duration", "exhaust_valve_lift",
        "spark_advance_idle"};
    return ids;
}

bool build_geometry(const ParamFile& p, EngineGeometry& g, std::vector<std::string>& errors) {
    const size_t before = errors.size();
    try {
        g.cylinders = p.value("cylinders").get<int>();
        g.crank_radius_m = p.number("stroke") / 2.0;
        g.rod_length_m = p.number("rod_length");
        g.cam_ratio = p.number("cam_ratio");
        g.firing_order = p.value("firing_order").get<std::vector<int>>();
        const auto& off = p.value("firing_tdc_offsets");
        g.tdc_offset_rad.assign(static_cast<size_t>(g.cylinders), 0.0);
        g.tdc_offset_deg.assign(static_cast<size_t>(g.cylinders), 0.0);
        g.firing_position.assign(static_cast<size_t>(g.cylinders), -1);
        if (static_cast<int>(g.firing_order.size()) != g.cylinders)
            errors.push_back("firing_order has " + std::to_string(g.firing_order.size()) + " entries, cylinders = " +
                             std::to_string(g.cylinders));
        for (size_t i = 0; i < g.firing_order.size(); ++i) {
            const int c = g.firing_order[i];
            if (c < 1 || c > g.cylinders) {
                errors.push_back("firing_order entry out of range: " + std::to_string(c));
                continue;
            }
            g.firing_position[static_cast<size_t>(c - 1)] = static_cast<int>(i);
        }
        for (int c = 1; c <= g.cylinders; ++c) {
            const std::string key = std::to_string(c);
            if (!off.contains(key)) {
                errors.push_back("firing_tdc_offsets has no entry for cylinder " + key);
                continue;
            }
            g.tdc_offset_deg[static_cast<size_t>(c - 1)] = off[key].get<double>();
            g.tdc_offset_rad[static_cast<size_t>(c - 1)] = off[key].get<double>() * kDeg;
            if (g.firing_position[static_cast<size_t>(c - 1)] < 0)
                errors.push_back("cylinder " + key + " missing from firing_order");
        }
        g.intake = {p.number("intake_open") * kDeg, p.number("intake_cam_duration") * kDeg, p.number("intake_valve_lift"),
                    p.number("intake_open"), p.number("intake_cam_duration")};
        g.exhaust = {p.number("exhaust_open") * kDeg, p.number("exhaust_cam_duration") * kDeg,
                     p.number("exhaust_valve_lift"), p.number("exhaust_open"), p.number("exhaust_cam_duration")};
        g.spark_phase_deg = 720.0 - p.number("spark_advance_idle");
        g.spark_phase_rad = g.spark_phase_deg * kDeg;
    } catch (const std::exception& e) {
        errors.push_back(std::string("malformed geometry parameter: ") + e.what());
    }
    if (g.crank_radius_m <= 0 || g.rod_length_m <= g.crank_radius_m)
        errors.push_back("invalid crank radius / rod length");
    return errors.size() == before;
}

}  // namespace vss
