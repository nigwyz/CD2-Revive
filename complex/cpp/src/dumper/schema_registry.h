#pragma once

#include <map>
#include <string>
#include <vector>

namespace troy::dumper {

// Runtime registry of everything the dumpers have discovered (entity fields, weapon columns,
// bone sockets, camera data). Mirrors the "SDK schema" tables of classic CS2/UE dumpers.
class SchemaRegistry {
  public:
    static SchemaRegistry& Instance();

    void Clear();
    void RegisterField(const std::string& kind, const std::string& field, const std::string& type);
    void RegisterSocket(const std::string& name, float offset_y, bool ok);
    void RegisterWeaponColumn(const std::string& name, const std::string& type);

    const std::vector<std::string>& Fields(const std::string& kind) const;
    const std::vector<std::string>& WeaponColumns() const { return weapon_columns_; }
    const std::vector<std::string>& Sockets() const { return sockets_; }

    // {"entity": {"field": "type"}, "sockets": {...}, "weapon_columns": [...]}
    std::string ToJson() const;

  private:
    SchemaRegistry() = default;
    std::map<std::string, std::map<std::string, std::string>> fields_;
    std::map<std::string, std::string> sockets_detail_;
    std::vector<std::string> sockets_;
    std::vector<std::string> weapon_columns_;
};

}  // namespace troy::dumper
