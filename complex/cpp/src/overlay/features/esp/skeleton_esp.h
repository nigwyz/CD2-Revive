#pragma once

#include "overlay/render/canvas.h"

namespace troy::features::esp {

// Parametric stick-figure skeleton inside the ESP box (same joint layout as the Python build).
void DrawSkeleton(render::Canvas& cv, const float box[4], ImU32 col, float thickness = 1.4f);

}  // namespace troy::features::esp
