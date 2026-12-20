#include "dumper/socket_dumper.h"

#include "dumper/schema_registry.h"

namespace troy::dumper {

void RegisterSocketDump(const nlohmann::json& data) {
    if (!data.is_object()) return;
    // Expected payload: {"sockets": {"head": {"ok": true, "offset_y": 17.7}, ...}}
    const auto it = data.find("sockets");
    if (it == data.end() || !it->is_object()) return;
    for (auto s = it->begin(); s != it->end(); ++s) {
        if (!s.value().is_object()) continue;
        const bool ok = s.value().value("ok", false);
        const float off = s.value().value("offset_y", 0.0f);
        SchemaRegistry::Instance().RegisterSocket(s.key(), off, ok);
    }
}

}  // namespace troy::dumper
