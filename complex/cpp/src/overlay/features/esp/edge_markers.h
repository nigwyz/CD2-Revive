#pragma once

#include "overlay/render/canvas.h"

#include <string>

namespace troy::features::esp {

// Off-screen target marker: dot + cross at the clamped border point, label next to it.
void DrawEdgeMarker(render::Canvas& cv, const float edge[2], const std::string& label, ImU32 col);

}  // namespace troy::features::esp
