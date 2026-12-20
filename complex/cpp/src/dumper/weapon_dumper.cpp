#include "dumper/weapon_dumper.h"

#include "dumper/schema_registry.h"

namespace troy::dumper {
namespace {

std::string JsonTypeName(const nlohmann::json& v) {
    if (v.is_boolean()) return "bool";
    if (v.is_number_integer()) return "int";
    if (v.is_number_float()) return "float";
    if (v.is_string()) return "str";
    if (v.is_array()) return "list";
    if (v.is_object()) return "dict";
    return "any";
}

}  // namespace

void RegisterWeaponDump(const nlohmann::json& data) {
    if (!data.is_object()) return;
    const auto it = data.find("guns");
    if (it == data.end() || !it->is_array() || it->empty()) return;
    const auto& first = (*it)[0];
    if (!first.is_object()) return;
    for (auto f = first.begin(); f != first.end(); ++f) {
        SchemaRegistry::Instance().RegisterWeaponColumn(f.key(), JsonTypeName(f.value()));
    }
}

}  // namespace troy::dumper
