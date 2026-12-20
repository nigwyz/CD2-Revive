#include "dumper/entity_dumper.h"

#include "dumper/schema_registry.h"

namespace troy::dumper {

void RegisterEntityDump(const nlohmann::json& data) {
    if (!data.is_object()) return;
    // Expected payload: {"classes": {"Avatar": {"id": "int", "position": "vec3", ...}, ...}}
    const auto it = data.find("classes");
    if (it == data.end() || !it->is_object()) return;
    for (auto cls = it->begin(); cls != it->end(); ++cls) {
        if (!cls.value().is_object()) continue;
        for (auto f = cls.value().begin(); f != cls.value().end(); ++f) {
            if (f.value().is_string()) {
                SchemaRegistry::Instance().RegisterField(cls.key(), f.key(), f.value().get<std::string>());
            }
        }
    }
}

}  // namespace troy::dumper
