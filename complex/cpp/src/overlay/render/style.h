#pragma once

#include "imgui.h"

#include <string>

namespace troy::config {
class Store;
}

namespace troy::render {

// Colour palette for everything the overlay draws ("TROY" honey/ink theme, mirrors the v24 build).
struct Palette {
    ImU32 honey = IM_COL32(245, 178, 61, 235);
    ImU32 honey_soft = IM_COL32(245, 178, 61, 56);
    ImU32 honey_lit = IM_COL32(255, 205, 110, 255);
    ImU32 ink = IM_COL32(8, 11, 18, 240);
    ImU32 ink_soft = IM_COL32(8, 11, 18, 0);
    ImU32 text = IM_COL32(245, 245, 250, 255);
    ImU32 text_dim = IM_COL32(160, 168, 180, 255);
    ImU32 header_text = IM_COL32(12, 16, 24, 255);

    ImU32 enemy_vis = IM_COL32(255, 90, 90, 255);
    ImU32 enemy_hid = IM_COL32(180, 107, 255, 255);
    ImU32 team = IM_COL32(90, 210, 122, 255);
    ImU32 fill = IM_COL32(26, 255, 48, 24);
    ImU32 skel_vis = IM_COL32(255, 90, 90, 255);
    ImU32 skel_hid = IM_COL32(180, 107, 255, 255);
    ImU32 line_vis = IM_COL32(255, 90, 90, 255);
    ImU32 line_hid = IM_COL32(180, 107, 255, 255);
    ImU32 fov = IM_COL32(255, 255, 255, 200);

    ImU32 hp_hi = IM_COL32(64, 255, 90, 255);
    ImU32 hp_lo = IM_COL32(255, 191, 38, 255);
    ImU32 hp_bg = IM_COL32(0, 0, 0, 180);

    ImU32 radar_bg = IM_COL32(12, 16, 24, 150);
    ImU32 radar_bd = IM_COL32(200, 210, 230, 150);
    ImU32 radar_loc = IM_COL32(255, 255, 255, 255);
    ImU32 radar_enemy = IM_COL32(255, 90, 90, 255);
    ImU32 radar_enemy_hid = IM_COL32(180, 107, 255, 200);
    ImU32 radar_team = IM_COL32(90, 210, 122, 255);

    ImU32 items[6] = {IM_COL32(160, 160, 170, 255), IM_COL32(160, 160, 170, 255),
                      IM_COL32(90, 170, 255, 255), IM_COL32(150, 110, 255, 255),
                      IM_COL32(250, 200, 80, 255), IM_COL32(255, 120, 90, 255)};
};

// Refreshes the global palette from the colour settings (col_* keys, RRGGBB or AARRGGBB).
void UpdatePalette(const config::Store& store);
const Palette& P();

// Parses "#RRGGBB" / "#AARRGGBB" into an ImU32 (ABGR layout used by ImGui).
ImU32 ParseHexColor(const std::string& hex, ImU32 fallback);

}  // namespace troy::render
