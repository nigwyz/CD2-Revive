#include "overlay/features/esp/edge_markers.h"

#include "overlay/render/draw_list.h"

#include <algorithm>

namespace troy::features::esp {

void DrawEdgeMarker(render::Canvas& cv, const float edge[2], const std::string& label, ImU32 col) {
    if (!cv.Valid()) return;
    const ImVec2 p = cv.N(edge[0], edge[1]);
    const float r = cv.S(8.0f);
    render::CircleFilled(cv, p, r * 0.75f, col);
    render::Line(cv, ImVec2(p.x - r * 1.35f, p.y), ImVec2(p.x + r * 1.35f, p.y), col, 1.6f);
    render::Line(cv, ImVec2(p.x, p.y - r * 1.35f), ImVec2(p.x, p.y + r * 1.35f), col, 1.6f);

    if (!label.empty()) {
        const float px = cv.S(15.0f);
        const float tw = render::TextWidth(label.c_str(), px);
        float tx = std::max(cv.S(8.0f), std::min(cv.w - tw - cv.S(8.0f), p.x - tw * 0.5f));
        float ty = p.y + r * 1.9f;
        if (ty > cv.h - px * 1.4f) ty = p.y - r * 1.9f - px * 1.1f;
        render::Text(cv, ImVec2(tx, ty), col, px, label.c_str(), false, true);
    }
}

}  // namespace troy::features::esp
