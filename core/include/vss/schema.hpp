// Small JSON Schema validator (subset of draft 2020-12) used to validate packages before loading (ADR-001 §3).
// Supported keywords: type, const, enum, required, properties, additionalProperties (bool or schema),
// minProperties, items (schema), minItems, maxItems, minimum, maximum, exclusiveMinimum, minLength, pattern.
// Any other keyword in a schema is an error, so an unsupported rule can never be skipped silently.
#pragma once
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace vss {

// Returns one message per violation, each prefixed with the JSON pointer of the offending value.
std::vector<std::string> validate_json(const nlohmann::json& schema, const nlohmann::json& doc);

const char* vehicle_schema_text();  // core/schema/vehicle.schema.json, embedded at build time
const char* state_schema_text();    // core/schema/state.schema.json

}  // namespace vss
