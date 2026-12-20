#pragma once

#include "nlohmann/json.hpp"

namespace troy::dumper {

// Registers discovered entity classes / fields (Avatar, PlayerAvatar, Chest, Airdrop, Vehicle4W,
// DeadPlayerBoxEntity, SceneItemEntity) into the SchemaRegistry.
void RegisterEntityDump(const nlohmann::json& data);

}  // namespace troy::dumper
