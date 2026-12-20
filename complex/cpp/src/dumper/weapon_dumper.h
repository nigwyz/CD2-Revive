#pragma once

#include "nlohmann/json.hpp"

namespace troy::dumper {

// Registers the weapon table columns (ca.info_gun.gData -> guns.json) in the SchemaRegistry.
void RegisterWeaponDump(const nlohmann::json& data);

}  // namespace troy::dumper
