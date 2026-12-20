#include "dumper/dumper.h"

#include "common/log.h"
#include "common/protocol.h"
#include "dumper/entity_dumper.h"
#include "dumper/schema_registry.h"
#include "dumper/weapon_dumper.h"
#include "dumper/socket_dumper.h"
#include "dumper/camera_dumper.h"
#include "nlohmann/json.hpp"
#include "overlay/bridge/bridge_server.h"
#include "overlay/bridge/command.h"

#include <fstream>
#include <map>

namespace troy::dumper {
namespace {

std::string KindToFile(const std::string& kind) {
    if (kind == "weapons") return "weapons.json";
    if (kind == "entities") return "entities.json";
    if (kind == "sockets") return "sockets.json";
    if (kind == "camera") return "camera.json";
    return kind + ".json";
}

}  // namespace

Dumper::Dumper(bridge::BridgeServer* bridge) : bridge_(bridge) {}

bool Dumper::Request(const std::string& kind) const {
    if (!bridge_ || !bridge_->Connected()) {
        TROY_LOG_WARN("dumper", "dump request '%s' skipped - agent not connected", kind.c_str());
        return false;
    }
    const bool ok = bridge_->SendLine(bridge::BuildDumpCommand(kind));
    TROY_LOG_INFO("dumper", "requested dump '%s' -> %s", kind.c_str(), ok ? "sent" : "failed");
    return ok;
}

std::string Dumper::LastFile(const std::string& kind) const {
    const auto it = last_files_.find(kind);
    return it == last_files_.end() ? std::string() : it->second;
}

bool Dumper::HandleMessage(const std::string& json_line) {
    try {
        const nlohmann::json j = nlohmann::json::parse(json_line);
        if (!j.is_object()) return false;
        if (j.value("t", std::string()) != protocol::kMsgDump) return false;
        const std::string kind = j.value("kind", std::string());
        const nlohmann::json data = j.contains("data") ? j["data"] : nlohmann::json::object();
        if (kind.empty()) return false;

        // Update the runtime registry using the per-kind C++ dump handlers.
        if (kind == "weapons") RegisterWeaponDump(data);
        else if (kind == "entities") RegisterEntityDump(data);
        else if (kind == "sockets") RegisterSocketDump(data);
        else if (kind == "camera") RegisterCameraDump(data);

        nlohmann::json doc;
        doc["kind"] = kind;
        doc["data"] = data;
        doc["schema"] = nlohmann::json::parse(SchemaRegistry::Instance().ToJson());

        const std::string path = output_dir_ + "\\" + KindToFile(kind);
        std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            TROY_LOG_ERR("dumper", "cannot write %s", path.c_str());
            return false;
        }
        out << doc.dump(1);
        out.close();
        last_files_[kind] = path;
        TROY_LOG_INFO("dumper", "dump '%s' saved -> %s", kind.c_str(), path.c_str());
        return true;
    } catch (const std::exception& ex) {
        TROY_LOG_WARN("dumper", "bad dump message: %s", ex.what());
        return false;
    }
}

}  // namespace troy::dumper
