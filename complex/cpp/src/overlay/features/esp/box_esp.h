#pragma once

#include "overlay/render/canvas.h"

namespace troy::features::esp {

// Draws an ESP box with corner accents from normalized box coordinates (top-left origin).
void DrawBox(render::Canvas& cv, const float box[4], ImU32 col, float thickness = 1.6f, bool filled = false, ImU32 fill_col = 0);

}  // namespace troy::features::esp
