#pragma once

#include <vector>

namespace troy::config {

enum class Tab { Aimbot = 0, Visuals = 1, Radar = 2, Misc = 3 };
constexpr int kTabCount = 4;

enum class RowType { Bool, Enum, Float, Action };

struct SchemaRow {
    Tab tab;
    const char* label;
    const char* key;
    RowType type;
    std::vector<const char*> enum_values;
    float minv = 0.0f;
    float maxv = 0.0f;
    float step = 0.0f;
};

const char* TabName(Tab tab);
const std::vector<SchemaRow>& ForTab(Tab tab);
const std::vector<SchemaRow>& AllRows();

}  // namespace troy::config
