#include "overlay/features/esp/hit_feed.h"

#include "overlay/bridge/snapshot.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <cstdio>
#include <string>

namespace troy::features::esp {

void DrawHitFeed(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid() || !rt.snapshot.valid || !rt.settings.GetBool("hit_log", true)) return;
    const float px = cv.S(15.0f);
    float y_design = 712.0f;
    int shown = 0;
    for (auto it = rt.snapshot.hits.rbegin(); it != rt.snapshot.hits.rend() && shown < 5; ++it, ++shown) {
        const double age = rt.now - it->ts;
        if (age < 0.0 || age > 4.0) continue;
        const int alpha = age > 3.0 ? static_cast<int>(255.0 * (4.0 - age)) : 255;
        char buf[128];
        if (!it->text.empty()) {
            std::snprintf(buf, sizeof(buf), "%s", it->text.c_str());
        } else {
            std::snprintf(buf, sizeof(buf), "HIT #%d  %+d  HP %d/%d", it->id, it->delta, it->hp, it->max_hp);
        }
        const ImU32 col = IM_COL32(255, 190, 80, alpha);
        const ImVec2 pos = cv.D(360.0f, y_design);
        render::Text(cv, pos, col, px, buf, false, true);
        y_design -= 20.0f;
    }
}

}  // namespace troy::features::esp
