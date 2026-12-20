#pragma once

#include "overlay/config/settings_schema.h"
#include "overlay/render/canvas.h"

#include <string>

namespace troy::state {
struct Runtime;
}

namespace troy::config {
class Store;
}

namespace troy::menu {

// Applies one adjustment step (+1 / -1) to a schema row (toggle, enum cycle, slider step or action).
// Returns true when the settings store changed.
bool AdjustRow(state::Runtime& rt, const config::SchemaRow& row, int dir);

// Value text shown right-aligned for a schema row ("ON"/"off", enum value, number, "RUN").
std::string ValueText(const config::Store& store, const config::SchemaRow& row);

// Draws `count` rows starting at row index `first` for a tab (design coordinates, y decreases per row).
void DrawRowList(render::Canvas& cv, const state::Runtime& rt, config::Tab tab, float left, float right,
                 float y_top, int first, int count, int selected_index);

}  // namespace troy::menu
