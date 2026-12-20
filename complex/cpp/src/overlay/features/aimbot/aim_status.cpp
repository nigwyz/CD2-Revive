#include "overlay/features/aimbot/aim_status.h"

#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <cstdio>

namespace troy::features::aimbot {

void DrawAimStatus(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid() || !rt.snapshot.valid || !rt.snapshot.aim_active) return;
    char buf[160];
    std::snprintf(buf, sizeof(buf), "LOCK #%d  dy %+.2f  dp %+.2f  lead %.2fs  ticks %lu",
                  rt.snapshot.aim_target,
                  static_cast<double>(rt.snapshot.aim_dyaw_deg),
                  static_cast<double>(rt.snapshot.aim_dpitch_deg),
                  static_cast<double>(rt.snapshot.aim_lead_s),
                  static_cast<unsigned long>(rt.snapshot.aim_ticks));
    render::Text(cv, cv.D(340.0f, 714.0f), IM_COL32(255, 190, 80, 235), cv.S(14.0f), buf, false, true);
}

}  // namespace troy::features::aimbot
