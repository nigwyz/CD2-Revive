#include "overlay/features/aimbot/fov_circle.h"

#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

namespace troy::features::aimbot {

void DrawFovCircle(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid()) return;
    if (!rt.settings.GetBool("aimbot", false) || !rt.settings.GetBool("show_fov_circle", true)) return;
    const float radius_px = cv.S(rt.settings.GetFloat("aim_fov_px", 120.0f));
    render::Circle(cv, ImVec2(cv.w * 0.5f, cv.h * 0.5f), radius_px, render::P().fov, 1.6f);
}

}  // namespace troy::features::aimbot
