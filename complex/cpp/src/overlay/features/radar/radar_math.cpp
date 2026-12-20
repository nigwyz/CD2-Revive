#include "overlay/features/radar/radar_math.h"

#include "common/math.h"
#include "overlay/render/draw_list.h"

namespace troy::features::radar {

bool ClampToDisc(float& x, float& y, float max_r) {
    const float len = math::Length2(x, y);
    if (len <= max_r) return false;
    if (len < 1e-3f) {
        x = 0.0f;
        y = max_r;
        return true;
    }
    const float k = max_r / len;
    x *= k;
    y *= k;
    return true;
}

void Chevron(render::Canvas& cv, ImVec2 at_px, float size_px, bool up, ImU32 col, float thick) {
    const float s = size_px;
    const float dir = up ? -1.0f : 1.0f;
    const ImVec2 l(at_px.x - s * 0.45f, at_px.y + dir * s * 0.15f);
    const ImVec2 c(at_px.x, at_px.y + dir * s);
    const ImVec2 r(at_px.x + s * 0.45f, at_px.y + dir * s * 0.15f);
    render::Line(cv, l, c, col, thick);
    render::Line(cv, c, r, col, thick);
}

}  // namespace troy::features::radar
