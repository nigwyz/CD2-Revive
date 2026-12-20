#pragma once

#include "common/math.h"
#include "overlay/render/canvas.h"

#include <string>
#include <vector>

namespace troy::features::esp {

// Draws a centered label with a simple collision avoid list (rectangles in pixels).
class LabelPool {
  public:
    void Clear() { placed_.clear(); }
    void Draw(render::Canvas& cv, ImVec2 anchor_px, const std::string& text, ImU32 col, float px_size, bool allow_nudge = true);
    bool TryPlace(render::Canvas& cv, ImVec2 center_px, const std::string& text, float px_size, math::Rect* out_rect);

  private:
    std::vector<math::Rect> placed_;
};

}  // namespace troy::features::esp
