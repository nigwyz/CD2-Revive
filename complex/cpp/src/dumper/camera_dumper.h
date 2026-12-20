#pragma once

#include "nlohmann/json.hpp"

namespace troy::dumper {

// Registers camera info (forward, angles, fov, design/window size) into the SchemaRegistry.
void RegisterCameraDump(const nlohmann::json& data);

}  // namespace troy::dumper
