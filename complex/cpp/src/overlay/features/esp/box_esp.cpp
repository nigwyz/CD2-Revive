#include "overlay/features/esp/box_esp.h"

#include "overlay/render/draw_list.h"

#include <algorithm>

namespace troy::features::esp {

void DrawBox(render::Canvas& cv, const float box[4], ImU32 col, float thickness, bool filled, ImU32 fill_col) {
    if (!cv.Valid()) return;
    const ImVec2 a = cv.N(box[0], box[1]);
    const ImVec2 b = cv.N(box[2], box[3]);
    if (filled) render::RectFilled(cv, a, b, fill_col);
    render::Rect(cv, a, b, col, thickness);

    // corner accents (matches v24: clen = min(16, w*0.35, h*0.22) design units)
    const float w = b.x - a.x;
    const float h = b.y - a.y;
    const float clen = std::min(cv.S(16.0f), std::min(w * 0.35f, h * 0.22f));
    if (clen < 2.0f) return;
    const float t = thickness + 0.6f;
    render::Line(cv, ImVec2(a.x, a.y), ImVec2(a.x + clen, a.y), col, t);
    render::Line(cv, ImVec2(a.x, a.y), ImVec2(a.x, a.y + clen), col, t);
    render::Line(cv, ImVec2(b.x, a.y), ImVec2(b.x - clen, a.y), col, t);
    render::Line(cv, ImVec2(b.x, a.y), ImVec2(b.x, a.y + clen), col, t);
    render::Line(cv, ImVec2(a.x, b.y), ImVec2(a.x + clen, b.y), col, t);
    render::Line(cv, ImVec2(a.x, b.y), ImVec2(a.x, b.y - clen), col, t);
    render::Line(cv, ImVec2(b.x, b.y), ImVec2(b.x - clen, b.y), col, t);
    render::Line(cv, ImVec2(b.x, b.y), ImVec2(b.x, b.y - clen), col, t);
}

}  // namespace troy::features::esp
