#include "overlay/features/esp/labels.h"

#include "overlay/render/draw_list.h"

namespace troy::features::esp {

bool LabelPool::TryPlace(render::Canvas& cv, ImVec2 center_px, const std::string& text, float px_size, math::Rect* out_rect) {
    const float tw = render::TextWidth(text.c_str(), px_size);
    const float th = px_size * 1.05f;
    for (int attempt = 0; attempt < 5; ++attempt) {
        const float cy = center_px.y + static_cast<float>(attempt) * (th + cv.S(6.0f));
        math::Rect r{center_px.x - tw * 0.5f - cv.S(3.0f), cy - th * 0.5f,
                     center_px.x + tw * 0.5f + cv.S(3.0f), cy + th * 0.5f};
        bool hit = false;
        for (const auto& p : placed_) {
            if (r.Overlaps(p)) { hit = true; break; }
        }
        if (!hit) {
            placed_.push_back(r);
            if (out_rect) *out_rect = r;
            return true;
        }
    }
    return false;
}

void LabelPool::Draw(render::Canvas& cv, ImVec2 anchor_px, const std::string& text, ImU32 col, float px_size, bool allow_nudge) {
    if (!cv.Valid() || text.empty()) return;
    const float tw = render::TextWidth(text.c_str(), px_size);
    const float th = px_size * 1.05f;
    float cx = anchor_px.x;
    float cy = anchor_px.y;
    if (allow_nudge) {
        for (int attempt = 0; attempt < 4; ++attempt) {
            math::Rect r{cx - tw * 0.5f - cv.S(3.0f), cy - th * 0.5f,
                         cx + tw * 0.5f + cv.S(3.0f), cy + th * 0.5f};
            bool hit = false;
            for (const auto& p : placed_) {
                if (r.Overlaps(p)) { hit = true; break; }
            }
            if (!hit) break;
            cy += th + cv.S(3.0f);
        }
    }
    placed_.push_back(math::Rect{cx - tw * 0.5f - cv.S(3.0f), cy - th * 0.5f,
                                 cx + tw * 0.5f + cv.S(3.0f), cy + th * 0.5f});
    render::Text(cv, ImVec2(cx, cy - th * 0.5f), col, px_size, text.c_str(), true, true);
}

}  // namespace troy::features::esp
