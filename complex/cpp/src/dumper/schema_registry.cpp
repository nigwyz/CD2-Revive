#include "dumper/schema_registry.h"

#include "nlohmann/json.hpp"

namespace troy::dumper {
namespace {
const std::vector<std::string> kEmpty;
}

SchemaRegistry& SchemaRegistry::Instance() {
    static SchemaRegistry registry;
    return registry;
}

void SchemaRegistry::Clear() {
    fields_.clear();
    sockets_detail_.clear();
    sockets_.clear();
    weapon_columns_.clear();
}

void SchemaRegistry::RegisterField(const std::string& kind, const std::string& field, const std::string& type) {
    fields_[kind][field] = type;
}

void SchemaRegistry::RegisterSocket(const std::string& name, float offset_y, bool ok) {
    sockets_detail_[name] = ok ? std::to_string(offset_y) : std::string("missing");
    for (auto& s : sockets_) {
        if (s == name) return;
    }
    sockets_.push_back(name);
}

void SchemaRegistry::RegisterWeaponColumn(const std::string& name, const std::string& type) {
    weapon_columns_.push_back(name + ":" + type);
}

const std::vector<std::string>& SchemaRegistry::Fields(const std::string& kind) const {
    const auto it = fields_.find(kind);
    if (it == fields_.end()) return kEmpty;
    static thread_local std::vector<std::string> tmp;
    tmp.clear();
    for (const auto& kv : it->second) tmp.push_back(kv.first + ":" + kv.second);
    return tmp;
}

std::string SchemaRegistry::ToJson() const {
    nlohmann::json j;
    j["entity"] = nlohmann::json::object();
    for (const auto& kind : fields_) {
        nlohmann::json fields = nlohmann::json::object();
        for (const auto& f : kind.second) fields[f.first] = f.second;
        j["entity"][kind.first] = fields;
    }
    j["sockets"] = nlohmann::json::object();
    for (const auto& s : sockets_detail_) j["sockets"][s.first] = s.second;
    j["weapon_columns"] = weapon_columns_;
    return j.dump();
}

}  // namespace troy::dumper
