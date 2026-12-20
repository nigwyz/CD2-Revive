#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::esp {

// Draws recent HP-drop events ("HIT #8992  -65  -> 35/100") as a fading feed under the status bar.
void DrawHitFeed(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::esp
