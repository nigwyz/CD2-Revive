#include "overlay/features/esp/health_bar.h"

#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"

namespace troy::features::esp {

void DrawHealthBar(render::Canvas& cv, const float box[4], int hp, int max_hp) {
    if (!cv.Valid() || max_hp <= 0) return;
    const ImVec2 tl = cv.N(box[0], box[1]);
    const ImVec2 br = cv.N(box[2], box[3]);
    const float height = cv.S(4.5f);
    const float gap = cv.S(4.0f);
    const ImVec2 a(tl.x, tl.y - gap - height);
    const ImVec2 b(br.x, tl.y - gap);
    float frac = static_cast<float>(hp) / static_cast<float>(max_hp);
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    const ImU32 fg = frac > 0.5f ? render::P().hp_hi : render::P().hp_lo;
    render::Bar(cv, a, b, frac, fg, render::P().hp_bg);
}

}  // namespace troy::features::esp
