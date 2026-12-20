#include "overlay/menu/widgets.h"

#include "common/log.h"
#include "overlay/config/settings.h"
#include "overlay/config/settings_io.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace troy::menu {
namespace {

void Autosave(state::Runtime& rt) {
    if (rt.settings.GetBool("menu_autosave", true) && !rt.settings_path.empty()) {
        config::SaveFile(rt.settings, rt.settings_path);
    }
}

bool RunAction(state::Runtime& rt, const char* key) {
    const std::string k = key;
    if (k == "_act_save") {
        config::SaveFile(rt.settings, rt.settings_path);
        return false;
    }
    if (k == "_act_load") {
        if (config::LoadFile(rt.settings, rt.settings_path)) {
            rt.settings.MarkDirty();  // force a resend to the agent
        }
        return false;
    }
    if (k == "_act_defaults") {
        rt.settings.ResetToDefaults();
        TROY_LOG_INFO("menu", "settings reset to defaults");
        Autosave(rt);
        return true;
    }
    if (k == "_act_tp") {
        rt.teleport_requested = true;
        TROY_LOG_INFO("menu", "teleport forward requested");
        return false;
    }
    return false;
}

}  // namespace

bool AdjustRow(state::Runtime& rt, const config::SchemaRow& row, int dir) {
    auto& s = rt.settings;
    if (row.type == config::RowType::Action) {
        return RunAction(rt, row.key);
    }
    bool changed = false;
    if (row.type == config::RowType::Bool) {
        const bool cur = s.GetBool(row.key, false);
        changed = s.SetBool(row.key, !cur);
    } else if (row.type == config::RowType::Enum) {
        const std::string cur = s.GetString(row.key);
        int idx = 0;
        for (size_t i = 0; i < row.enum_values.size(); ++i) {
            if (cur == row.enum_values[i]) { idx = static_cast<int>(i); break; }
        }
        const int n = static_cast<int>(row.enum_values.size());
        if (n > 0) {
            int next = (idx + (dir >= 0 ? 1 : -1)) % n;
            if (next < 0) next += n;
            changed = s.SetString(row.key, row.enum_values[next]);
        }
    } else if (row.type == config::RowType::Float) {
        float cur = s.GetFloat(row.key, row.minv);
        float next = cur + row.step * (dir >= 0 ? 1.0f : -1.0f);
        next = std::max(row.minv, std::min(row.maxv, next));
        next = std::floor(next * 1000.0f + (next >= 0 ? 0.5f : -0.5f)) / 1000.0f;
        changed = s.SetFloat(row.key, next);
    }
    if (changed) Autosave(rt);
    return changed;
}

std::string ValueText(const config::Store& s, const config::SchemaRow& row) {
    if (row.type == config::RowType::Action) return "RUN";
    if (row.type == config::RowType::Bool) return s.GetBool(row.key, false) ? "ON" : "off";
    if (row.type == config::RowType::Enum) return s.GetString(row.key);
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%g", static_cast<double>(s.GetFloat(row.key, row.minv)));
    return buf;
}

void DrawRowList(render::Canvas& cv, const state::Runtime& rt, config::Tab tab, float left, float right,
                 float y_top, int first, int count, int selected_index) {
    const auto& rows = config::ForTab(tab);
    const auto& pal = render::P();
    const float label_px = cv.S(16.0f);
    const float row_step = 26.0f;

    for (int k = 0; k < count; ++k) {
        const int i = first + k;
        if (i < 0 || i >= static_cast<int>(rows.size())) break;
        const auto& row = rows[i];
        const float ry = y_top - static_cast<float>(k) * row_step;
        const bool selected = (i == selected_index);

        if (selected) {
            render::RectFilled(cv, cv.D(left + 8.0f, ry + 11.5f), cv.D(right - 8.0f, ry - 11.5f), pal.honey_soft);
        }

        const std::string value = ValueText(rt.settings, row);
        const ImU32 lcol = selected ? pal.text : IM_COL32(220, 224, 236, 235);
        const bool on = (row.type == config::RowType::Bool) ? rt.settings.GetBool(row.key, false) : true;
        const ImU32 vcol = (row.type == config::RowType::Bool && !on) ? IM_COL32(160, 168, 180, 220)
                                                                     : (selected ? pal.honey_lit : pal.honey);

        render::Text(cv, cv.D(left + 20.0f, ry), lcol, label_px, row.label, false, true);
        // right-aligned value around x = right - 70 (same anchor as the v24 DrawNode menu)
        const ImVec2 vpos = cv.D(right - 70.0f, ry);
        render::Text(cv, ImVec2(vpos.x, vpos.y), vcol, label_px, value.c_str(), true, true);
    }
}

}  // namespace troy::menu
