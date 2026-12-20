#include "overlay/features/esp/esp.h"

#include "overlay/features/esp/box_esp.h"
#include "overlay/features/esp/edge_markers.h"
#include "overlay/features/esp/health_bar.h"
#include "overlay/features/esp/hit_feed.h"
#include "overlay/features/esp/labels.h"
#include "overlay/features/esp/skeleton_esp.h"
#include "overlay/features/esp/world_items.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <algorithm>
#include <string>

namespace troy::features::esp {

void Draw(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid()) return;
    const auto& s = rt.settings;
    const auto& pal = render::P();
    const bool show_enemy = s.GetBool("show_enemy", true);
    const bool show_box = s.GetBool("show_box", true);
    const bool box_fill = s.GetBool("box_fill", true);
    const bool show_skel = s.GetBool("show_skeleton", true);
    const bool show_hp = s.GetBool("show_hp", true);
    const bool show_line = s.GetBool("show_line", false);
    const bool show_edge = s.GetBool("show_edge", true);
    const bool show_team = s.GetBool("show_team", true);
    const float far_marker_h = s.GetFloat("far_marker_h", 14.0f);
    const float label_px = cv.S(16.0f);
    const float box_thick = cv.S(1.8f);
    const float skel_thick = cv.S(1.4f);

    LabelPool pool;
    pool.Clear();

    if (show_enemy && rt.snapshot.valid) {
        for (const auto& e : rt.snapshot.entities) {
            if (e.team && !show_team) continue;
            const ImU32 col = e.team ? pal.team : (e.visible ? pal.enemy_vis : pal.enemy_hid);
            const ImU32 skcol = e.team ? pal.team : (e.visible ? pal.skel_vis : pal.skel_hid);
            const ImU32 lcol = e.team ? pal.team : (e.visible ? pal.enemy_vis : pal.enemy_hid);

            // label text is assembled by the agent (it knows distance / HP / weapon name / toggles)
            const std::string& label = e.name;

            if (!e.has_box) {
                if (e.has_edge && show_edge) {
                    DrawEdgeMarker(cv, e.edge, label, col);
                }
                continue;
            }

            const ImVec2 tl = cv.N(e.box[0], e.box[1]);
            const ImVec2 br = cv.N(e.box[2], e.box[3]);
            const float design_h = (e.box[3] - e.box[1]) * 750.0f;

            if (show_line) {
                const float cx = cv.w * 0.5f;
                render::Line(cv, ImVec2(cx, cv.h), ImVec2((tl.x + br.x) * 0.5f, br.y), lcol, 1.3f);
            }

            if (design_h < far_marker_h) {
                // far marker (dot + cross) with label above
                const float fx = (tl.x + br.x) * 0.5f;
                const float fy = (tl.y + br.y) * 0.5f;
                const float r = cv.S(5.0f);
                render::CircleFilled(cv, ImVec2(fx, fy), r, col);
                render::Line(cv, ImVec2(fx - r * 1.6f, fy), ImVec2(fx + r * 1.6f, fy), col, 1.4f);
                render::Line(cv, ImVec2(fx, fy - r * 1.6f), ImVec2(fx, fy + r * 1.6f), col, 1.4f);
                if (!label.empty()) {
                    pool.Draw(cv, ImVec2(fx, fy - cv.S(18.0f)), label, lcol, label_px, true);
                }
                continue;
            }

            if (show_box) DrawBox(cv, e.box, col, box_thick, box_fill, pal.fill);
            if (show_skel) DrawSkeleton(cv, e.box, skcol, skel_thick);
            if (show_hp && e.max_hp > 0) DrawHealthBar(cv, e.box, e.hp, e.max_hp);
            if (!label.empty()) {
                float ly = tl.y - cv.S(10.0f);
                if (ly < label_px) ly = br.y + label_px * 0.9f;
                pool.Draw(cv, ImVec2((tl.x + br.x) * 0.5f, ly), label, lcol, label_px, true);
            }
        }
    }

    DrawWorldItems(rt, cv);
    DrawHitFeed(rt, cv);
}

}  // namespace troy::features::esp
