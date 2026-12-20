#include "overlay/features/radar/radar.h"

#include "common/math.h"
#include "overlay/features/radar/radar_math.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <cmath>

namespace troy::features::radar {

void Draw(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid() || !rt.settings.GetBool("radar", true)) return;
    const auto& s = rt.settings;
    const auto& pal = render::P();

    RadarGeom g;
    g.radius = s.GetFloat("radar_size", 68.0f);
    g.cx = s.GetFloat("radar_x", 108.0f);
    g.cy = s.GetFloat("radar_y", 142.0f);

    const ImVec2 center = cv.D(g.cx, g.cy);
    const float r_px = cv.S(g.radius);

    // background disc + rings
    render::CircleFilled(cv, center, r_px, pal.radar_bg);
    if (s.GetBool("radar_border", true)) {
        render::Circle(cv, center, r_px, pal.radar_bd, 1.6f);
        render::Circle(cv, center, r_px * 0.5f, pal.radar_bd, 1.2f);
    }

    // view cone (two lines at +/- 0.40 rad around the up axis in radar-plane coordinates)
    {
        const float cone_len = r_px * 0.55f;
        const float dx = std::sin(0.40f);
        const float dy = std::cos(0.40f);
        render::Line(cv, center, ImVec2(center.x - dx * cone_len, center.y - dy * cone_len), pal.radar_bd, 1.4f);
        render::Line(cv, center, ImVec2(center.x + dx * cone_len, center.y - dy * cone_len), pal.radar_bd, 1.4f);
    }

    if (rt.snapshot.valid) {
        const bool draw_team = s.GetBool("radar_draw_team", true);
        const bool by_team = s.GetBool("radar_color_by_team", false);
        const bool height_ticks = s.GetBool("radar_height", true);
        const bool adv_uav = s.GetBool("adv_uav", true);
        const float dot_px = cv.S(3.2f);

        for (const auto& e : rt.snapshot.entities) {
            if (!e.has_radar) continue;
            if (e.team && !draw_team) continue;
            float rx = e.radar[0] * g.radius;
            float ry = e.radar[1] * g.radius;
            const float len = math::Length2(rx, ry);
            ClampToDisc(rx, ry, g.radius * 0.97f);
            (void)len;
            const ImVec2 p = cv.D(g.cx + rx, g.cy + ry);

            ImU32 col;
            if (e.team) col = pal.radar_team;
            else if (by_team) col = pal.radar_enemy;
            else col = e.visible ? pal.radar_enemy : pal.radar_enemy_hid;

            render::CircleFilled(cv, p, dot_px, col);
            if (height_ticks) {
                if (e.height_delta > 25.0f) Chevron(cv, ImVec2(p.x, p.y + dot_px * 1.4f), cv.S(5.0f), false, col, 1.3f);
                else if (e.height_delta < -25.0f) Chevron(cv, ImVec2(p.x, p.y - dot_px * 1.4f), cv.S(5.0f), true, col, 1.3f);
            }
            if (adv_uav && e.has_facing) {
                const float fx = e.facing[0];
                const float fy = e.facing[1];
                const float fl = math::Length2(fx, fy);
                if (fl > 1e-4f) {
                    const float tick = cv.S(6.5f);
                    render::Line(cv, p, ImVec2(p.x + fx / fl * tick, p.y - fy / fl * tick), col, 1.3f);
                }
            }
        }
    }

    // local player dot at the centre
    render::CircleFilled(cv, center, cv.S(3.6f), pal.radar_loc);
}

}  // namespace troy::features::radar
