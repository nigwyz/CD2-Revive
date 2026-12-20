#include "overlay/render/style.h"

#include "overlay/config/settings.h"

#include <cstdio>
#include <cstdlib>

namespace troy::render {
namespace {

Palette g_palette;

unsigned ParseByte(const std::string& t, size_t pos) {
    if (pos + 1 >= t.size()) return 0;
    const char b[3] = {t[pos], t[pos + 1], '\0'};
    return static_cast<unsigned>(std::strtoul(b, nullptr, 16));
}

}  // namespace

ImU32 ParseHexColor(const std::string& hex, ImU32 fallback) {
    std::string t;
    for (char c : hex) {
        if (c == '#' || c == ' ') continue;
        t.push_back(c);
    }
    if (t.size() == 6) {
        const unsigned r = ParseByte(t, 0), g = ParseByte(t, 2), b = ParseByte(t, 4);
        return IM_COL32(r, g, b, 255);
    }
    if (t.size() == 8) {
        const unsigned a = ParseByte(t, 0), r = ParseByte(t, 2), g = ParseByte(t, 4), b = ParseByte(t, 6);
        return IM_COL32(r, g, b, a);
    }
    return fallback;
}

void UpdatePalette(const config::Store& s) {
    g_palette.enemy_vis = ParseHexColor(s.GetString("col_enemy_vis", "#ff5a5a"), g_palette.enemy_vis);
    g_palette.enemy_hid = ParseHexColor(s.GetString("col_enemy_hid", "#b46bff"), g_palette.enemy_hid);
    g_palette.team = ParseHexColor(s.GetString("col_team", "#5ad27a"), g_palette.team);
    g_palette.fill = ParseHexColor(s.GetString("col_fill", "#1aff3030"), g_palette.fill);
    g_palette.skel_vis = ParseHexColor(s.GetString("col_skel_vis", "#ff5a5a"), g_palette.skel_vis);
    g_palette.skel_hid = ParseHexColor(s.GetString("col_skel_hid", "#b46bff"), g_palette.skel_hid);
    g_palette.line_vis = ParseHexColor(s.GetString("col_line_vis", "#ff5a5a"), g_palette.line_vis);
    g_palette.line_hid = ParseHexColor(s.GetString("col_line_hid", "#b46bff"), g_palette.line_hid);
    g_palette.fov = ParseHexColor(s.GetString("col_fov", "#ffffff"), g_palette.fov);
    g_palette.radar_bg = ParseHexColor(s.GetString("col_radar_bg", "#990c1018"), g_palette.radar_bg);
    g_palette.radar_bd = ParseHexColor(s.GetString("col_radar_border", "#99c8d2e6"), g_palette.radar_bd);
    g_palette.radar_loc = ParseHexColor(s.GetString("col_radar_local", "#ffffffff"), g_palette.radar_loc);
    g_palette.radar_enemy = ParseHexColor(s.GetString("col_radar_enemy", "#ffff5a5a"), g_palette.radar_enemy);
    g_palette.radar_enemy_hid = ParseHexColor(s.GetString("col_radar_enemy_hid", "#ccb46bff"), g_palette.radar_enemy_hid);
    g_palette.radar_team = ParseHexColor(s.GetString("col_radar_team", "#ff5ad27a"), g_palette.radar_team);
}

const Palette& P() { return g_palette; }

}  // namespace troy::render
