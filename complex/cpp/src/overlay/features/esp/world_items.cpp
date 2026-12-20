#include "overlay/features/esp/world_items.h"

#include "overlay/bridge/snapshot.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <algorithm>

namespace troy::features::esp {
namespace {

bool KindEnabled(const state::Runtime& rt, const std::string& kind) {
    if (kind == "chest") return rt.settings.GetBool("show_chest", false);
    if (kind == "airdrop") return rt.settings.GetBool("show_airdrop", false);
    if (kind == "vehicle") return rt.settings.GetBool("show_vehicle", false);
    if (kind == "deadbox") return rt.settings.GetBool("show_deadbox", false);
    return false;
}

}  // namespace

void DrawWorldItems(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid() || !rt.snapshot.valid) return;
    const auto& pal = render::P();
    const float label_px = cv.S(16.0f);
    const float max_dist = rt.settings.GetFloat("max_drop_dist", 1500.0f);

    for (const auto& it : rt.snapshot.items) {
        if (!KindEnabled(rt, it.kind)) continue;
        if (it.dist_m > max_dist) continue;
        const ImVec2 p = cv.N(it.x, it.y);
        if (p.x < -cv.S(40.0f) || p.x > cv.w + cv.S(40.0f) || p.y < -cv.S(40.0f) || p.y > cv.h + cv.S(40.0f)) continue;

        const int r = std::max(0, std::min(5, it.rarity));
        const ImU32 col = pal.items[r];
        const float dot = cv.S(5.0f);
        render::CircleFilled(cv, p, dot, col);
        render::Line(cv, ImVec2(p.x - dot * 1.7f, p.y), ImVec2(p.x + dot * 1.7f, p.y), col, 1.5f);
        render::Line(cv, ImVec2(p.x, p.y - dot * 1.7f), ImVec2(p.x, p.y + dot * 1.7f), col, 1.5f);

        const float tw = render::TextWidth(it.label.c_str(), label_px);
        float lx = std::max(cv.S(8.0f), std::min(cv.w - tw - cv.S(8.0f), p.x - tw * 0.5f));
        float ly = p.y + cv.S(16.0f);
        if (ly > cv.h - label_px * 1.3f) ly = p.y - label_px * 1.6f;
        render::Text(cv, ImVec2(lx, ly), col, label_px, it.label.c_str(), false, true);
    }
}

}  // namespace troy::features::esp
