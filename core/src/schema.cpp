#include "vss/schema.hpp"

#include <cstdio>
#include <regex>
#include <set>

namespace vss {

using nlohmann::json;

static const std::set<std::string>& supported() {
    static const std::set<std::string> k = {"$schema", "$id", "title", "description", "type", "const", "enum",
                                            "required", "properties", "additionalProperties", "minProperties", "items",
                                            "minItems", "maxItems", "minimum", "maximum", "exclusiveMinimum",
                                            "minLength", "pattern"};
    return k;
}

static bool type_matches(const std::string& t, const json& v) {
    if (t == "object") return v.is_object();
    if (t == "array") return v.is_array();
    if (t == "string") return v.is_string();
    if (t == "boolean") return v.is_boolean();
    if (t == "null") return v.is_null();
    if (t == "integer") return v.is_number_integer() || (v.is_number_float() && v.get<double>() == static_cast<double>(static_cast<long long>(v.get<double>())));
    if (t == "number") return v.is_number();
    return false;
}

static void validate(const json& s, const json& v, const std::string& ptr, std::vector<std::string>& err) {
    if (s.is_boolean()) {
        if (!s.get<bool>()) err.push_back(ptr + ": not allowed");
        return;
    }
    if (!s.is_object()) {
        err.push_back(ptr + ": invalid schema node");
        return;
    }
    for (auto it = s.begin(); it != s.end(); ++it)
        if (!supported().count(it.key())) err.push_back(ptr + ": schema keyword '" + it.key() + "' is not supported by the validator");

    const std::string at = ptr.empty() ? "/" : ptr;
    if (s.contains("type")) {
        bool ok = false;
        if (s["type"].is_string()) ok = type_matches(s["type"].get<std::string>(), v);
        else for (const auto& t : s["type"]) ok = ok || type_matches(t.get<std::string>(), v);
        if (!ok) {
            err.push_back(at + ": expected type " + s["type"].dump() + ", got " + std::string(v.type_name()));
            return;
        }
    }
    if (s.contains("const") && v != s["const"]) err.push_back(at + ": must equal " + s["const"].dump());
    if (s.contains("enum")) {
        bool found = false;
        for (const auto& e : s["enum"]) found = found || e == v;
        if (!found) err.push_back(at + ": must be one of " + s["enum"].dump());
    }
    if (v.is_object()) {
        if (s.contains("required"))
            for (const auto& r : s["required"])
                if (!v.contains(r.get<std::string>())) err.push_back(at + ": missing required property '" + r.get<std::string>() + "'");
        if (s.contains("minProperties") && v.size() < s["minProperties"].get<size_t>())
            err.push_back(at + ": needs at least " + s["minProperties"].dump() + " properties");
        const json* props = s.contains("properties") ? &s["properties"] : nullptr;
        for (auto it = v.begin(); it != v.end(); ++it) {
            const std::string child = ptr + "/" + it.key();
            if (props && props->contains(it.key())) {
                validate((*props)[it.key()], it.value(), child, err);
            } else if (s.contains("additionalProperties")) {
                const json& ap = s["additionalProperties"];
                if (ap.is_boolean()) {
                    if (!ap.get<bool>()) err.push_back(child + ": unknown property");
                } else {
                    validate(ap, it.value(), child, err);
                }
            }
        }
    }
    if (v.is_array()) {
        if (s.contains("minItems") && v.size() < s["minItems"].get<size_t>())
            err.push_back(at + ": needs at least " + s["minItems"].dump() + " items");
        if (s.contains("maxItems") && v.size() > s["maxItems"].get<size_t>())
            err.push_back(at + ": allows at most " + s["maxItems"].dump() + " items");
        if (s.contains("items"))
            for (size_t i = 0; i < v.size(); ++i) validate(s["items"], v[i], ptr + "/" + std::to_string(i), err);
    }
    if (v.is_number()) {
        const double x = v.get<double>();
        char got[48];
        std::snprintf(got, sizeof got, " (value %.17g)", x);  // C2.26: the message names field, limit and value
        if (s.contains("minimum") && x < s["minimum"].get<double>())
            err.push_back(at + ": below minimum " + s["minimum"].dump() + got);
        if (s.contains("maximum") && x > s["maximum"].get<double>())
            err.push_back(at + ": above maximum " + s["maximum"].dump() + got);
        if (s.contains("exclusiveMinimum") && x <= s["exclusiveMinimum"].get<double>())
            err.push_back(at + ": must be greater than " + s["exclusiveMinimum"].dump() + got);
    }
    if (v.is_string()) {
        const std::string str = v.get<std::string>();
        if (s.contains("minLength") && str.size() < s["minLength"].get<size_t>()) err.push_back(at + ": string too short");
        if (s.contains("pattern") && !std::regex_search(str, std::regex(s["pattern"].get<std::string>(), std::regex::ECMAScript)))
            err.push_back(at + ": '" + str + "' does not match pattern " + s["pattern"].dump());
    }
}

std::vector<std::string> validate_json(const json& schema, const json& doc) {
    std::vector<std::string> err;
    validate(schema, doc, "", err);
    return err;
}

}  // namespace vss
