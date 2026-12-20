#pragma once

#include "nlohmann/json.hpp"

namespace troy::dumper {

// Registers model socket offsets (head / neck / chest ...) discovered by the agent dumper.
void RegisterSocketDump(const nlohmann::json& data);

}  // namespace troy::dumper
