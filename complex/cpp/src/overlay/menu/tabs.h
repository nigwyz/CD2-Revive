#pragma once

#include "overlay/config/settings_schema.h"
#include "overlay/render/canvas.h"

#include <string>

namespace troy::state {
struct Runtime;
}

namespace troy::menu {

// One function per menu tab: draws the visible row slice for that tab.
void DrawAimbotTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected);
void DrawVisualsTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected);
void DrawRadarTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected);
void DrawMiscTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected);

// Short live status strings shown in the menu footer for the active tab.
std::string AimbotStatus(const state::Runtime& rt);
std::string VisualsStatus(const state::Runtime& rt);
std::string RadarStatus(const state::Runtime& rt);
std::string MiscStatus(const state::Runtime& rt);

}  // namespace troy::menu
