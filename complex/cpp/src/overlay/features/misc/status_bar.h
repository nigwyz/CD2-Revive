#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::misc {

// Top-of-screen status line: build tag, agent link, entity counts, aim/trigger state, frame rate.
void DrawStatusBar(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::misc
