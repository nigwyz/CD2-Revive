#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::esp {

// Draws all entity visuals (boxes, skeleton, HP, labels, edge markers, far markers, items, hit feed).
void Draw(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::esp
