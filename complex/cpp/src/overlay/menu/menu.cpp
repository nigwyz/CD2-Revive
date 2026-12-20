#include "overlay/menu/menu.h"

#include "common/protocol.h"
#include "common/version.h"
#include "overlay/config/settings_io.h"
#include "overlay/config/settings_schema.h"
#include "overlay/input/hotkeys.h"
#include "overlay/menu/tabs.h"
#include "overlay/menu/widgets.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace troy::menu {
namespace {

// design-space layout (1334x750, bottom-left origin) — same as the v24 menu
constexpr float kLeft = 347.0f;
constexpr float kRight = 987.0f;
constexpr float kTop = 654.0f;
constexpr float kBottom = 62.0f;
constexpr float kHeaderH = 32.0f;
constexpr float kRowStep = 26.0f;
constexpr int kVisibleRows = 17;

std::string MenuKeyName(const state::Runtime& rt) {
    const int vk = rt.settings.GetInt("menu_key", protocol::kVkJ);
    switch (vk) {
        case protocol::kVkJ: return "J";
        case protocol::kVkInsert: return "INS";
        case 0x75: return "F6";
        case 0x2E: return "DEL";
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%X", vk);
    return buf;
}

}  // namespace

void HandleKeys(state::Runtime& rt) {
#ifdef TROY_SIMPLE
    (void)rt;   // stable edition: no interactive menu
    return;
#else
    using namespace troy::input;
    auto& s = rt.settings;
    int tab = std::max(0, std::min(config::kTabCount - 1, rt.menu_tab));

    // tab switching: Q / E cycle, 1..4 jump (TAB is the game's backpack key, ENTER opens chat)
    if (WasPressed(protocol::kVkE)) tab = (tab + 1) % config::kTabCount;
    if (WasPressed(protocol::kVkQ)) tab = (tab + config::kTabCount - 1) % config::kTabCount;
    for (int i = 0; i < config::kTabCount; ++i) {
        if (WasPressed(protocol::kVk1 + i)) tab = i;
    }
    if (tab != rt.menu_tab) {
        rt.menu_tab = tab;
        rt.menu_idx = 0;
    }

    const auto& rows = config::ForTab(static_cast<config::Tab>(rt.menu_tab));
    if (rows.empty()) return;
    int idx = std::max(0, std::min(static_cast<int>(rows.size()) - 1, rt.menu_idx));
    if (WasPressed(protocol::kVkDown)) idx = std::min(static_cast<int>(rows.size()) - 1, idx + 1);
    if (WasPressed(protocol::kVkUp)) idx = std::max(0, idx - 1);

    const config::SchemaRow& row = rows[idx];
    bool changed = false;
    if (WasPressed(protocol::kVkRight)) changed |= AdjustRow(rt, row, +1);
    if (WasPressed(protocol::kVkLeft)) changed |= AdjustRow(rt, row, -1);
    if (WasPressed(protocol::kVkSpace)) changed |= AdjustRow(rt, row, +1);
    if (WasPressed(protocol::kVkBack)) {
        if (s.ResetKeyToDefault(row.key)) {
            changed = true;
            if (s.GetBool("menu_autosave", true)) config::SaveFile(s, rt.settings_path);
        }
    }
    (void)changed;
    rt.menu_idx = idx;
#endif
}

void Draw(const state::Runtime& rt, render::Canvas& cv) {
#ifdef TROY_SIMPLE
    (void)rt;   // stable edition: no interactive menu
    (void)cv;
    return;
#else
    if (!cv.Valid()) return;
    const auto& pal = render::P();
    const auto tab = static_cast<config::Tab>(std::max(0, std::min(config::kTabCount - 1, rt.menu_tab)));
    const auto& rows = config::ForTab(tab);
    if (rows.empty()) return;

    const int nidx = std::max(0, std::min(static_cast<int>(rows.size()) - 1, rt.menu_idx));

    // panel background + border + header bar
    render::RectFilled(cv, cv.D(kLeft, kBottom), cv.D(kRight, kTop), IM_COL32(8, 12, 19, 240));
    render::Rect(cv, cv.D(kLeft, kBottom), cv.D(kRight, kTop), IM_COL32(245, 178, 61, 230), cv.S(1.4f));
    render::RectFilled(cv, cv.D(kLeft, kTop - kHeaderH), cv.D(kRight, kTop), pal.honey);

    // header text
    {
        char hdr[128];
        std::snprintf(hdr, sizeof(hdr), "CDREVIVE S18  //  %s v%s   [%s] close   [Q/E/1-4] tabs",
                      TROY_NAME, TROY_VERSION, MenuKeyName(rt).c_str());
        render::Text(cv, cv.D(kLeft + 12.0f, kTop - 16.0f), pal.header_text, cv.S(17.0f), hdr, false, false);
    }

    // tabs
    {
        float tx = kLeft + 16.0f;
        const float tab_px = cv.S(16.0f);
        for (int j = 0; j < config::kTabCount; ++j) {
            const std::string name = config::TabName(static_cast<config::Tab>(j));
            const bool active = (j == rt.menu_tab);
            const std::string label = active ? ("[ " + name + " ]") : (" " + name + " ");
            const ImU32 col = active ? pal.honey : IM_COL32(140, 153, 173, 235);
            render::Text(cv, cv.D(tx, kTop - 50.0f), col, tab_px, label.c_str(), false, false);
            tx += 15.0f * static_cast<float>(name.size()) + 46.0f;
        }
    }

    // visible row slice
    const int total = static_cast<int>(rows.size());
    int first = 0;
    if (nidx >= kVisibleRows) first = nidx - kVisibleRows + 1;
    const int count = std::min(kVisibleRows, total - first);
    const float rows_top = kTop - 82.0f;
    switch (tab) {
        case config::Tab::Aimbot: DrawAimbotTab(cv, rt, kLeft, kRight, rows_top, first, count, nidx); break;
        case config::Tab::Visuals: DrawVisualsTab(cv, rt, kLeft, kRight, rows_top, first, count, nidx); break;
        case config::Tab::Radar: DrawRadarTab(cv, rt, kLeft, kRight, rows_top, first, count, nidx); break;
        case config::Tab::Misc: DrawMiscTab(cv, rt, kLeft, kRight, rows_top, first, count, nidx); break;
    }
    (void)kRowStep;

    // footer hints + live tab status
    render::Text(cv, cv.D(kLeft + 12.0f, kBottom + 14.0f),
                 IM_COL32(140, 153, 173, 220), cv.S(13.0f),
                 "UP/DOWN move   LEFT/RIGHT change   SPACE toggle/run   BKSP reset   F11 save   F12 load   END panic",
                 false, false);
    std::string status;
    switch (tab) {
        case config::Tab::Aimbot: status = AimbotStatus(rt); break;
        case config::Tab::Visuals: status = VisualsStatus(rt); break;
        case config::Tab::Radar: status = RadarStatus(rt); break;
        case config::Tab::Misc: status = MiscStatus(rt); break;
    }
    if (!status.empty()) {
        render::Text(cv, cv.D(kRight - 12.0f, kTop + 16.0f), pal.honey, cv.S(13.0f), status.c_str(), false, true);
    }
#endif
}

}  // namespace troy::menu
