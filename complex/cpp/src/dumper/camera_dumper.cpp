#include "dumper/camera_dumper.h"

#include "dumper/schema_registry.h"

namespace troy::dumper {

void RegisterCameraDump(const nlohmann::json& data) {
    if (!data.is_object()) return;
    for (auto f = data.begin(); f != data.end(); ++f) {
        if (f.value().is_boolean()) SchemaRegistry::Instance().RegisterField("Camera", f.key(), "bool");
        else if (f.value().is_number_integer()) SchemaRegistry::Instance().RegisterField("Camera", f.key(), "int");
        else if (f.value().is_number_float()) SchemaRegistry::Instance().RegisterField("Camera", f.key(), "float");
        else if (f.value().is_string()) SchemaRegistry::Instance().RegisterField("Camera", f.key(), "str");
        else if (f.value().is_array()) SchemaRegistry::Instance().RegisterField("Camera", f.key(), "list");
        else if (f.value().is_object()) SchemaRegistry::Instance().RegisterField("Camera", f.key(), "dict");
    }
}

}  // namespace troy::dumper
