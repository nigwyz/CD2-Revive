#include "overlay/bridge/command.h"

#include "common/protocol.h"
#include "nlohmann/json.hpp"
#include "overlay/config/settings.h"

namespace troy::bridge {

std::string BuildSettingsCommand(const config::Store& store) {
    nlohmann::json j;
    j["t"] = protocol::kMsgSettings;
    j["values"] = nlohmann::json::parse(store.ToJsonString());
    return j.dump();
}

std::string BuildInputCommand(bool aim_down, bool panic) {
    nlohmann::json j;
    j["t"] = protocol::kMsgInput;
    j["aim_down"] = aim_down;
    j["panic"] = panic;
    return j.dump();
}

std::string BuildTeleportCommand(float dist_m) {
    nlohmann::json j;
    j["t"] = protocol::kMsgAction;
    j["name"] = protocol::kActionTeleport;
    j["dist"] = dist_m;
    return j.dump();
}

std::string BuildDumpCommand(const std::string& kind) {
    nlohmann::json j;
    j["t"] = protocol::kMsgAction;
    j["name"] = protocol::kActionDump;
    j["kind"] = kind;
    return j.dump();
}

}  // namespace troy::bridge
