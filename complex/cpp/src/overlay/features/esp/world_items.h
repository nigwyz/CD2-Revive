#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::esp {

// World item markers (chests, airdrops, vehicles, dead boxes) filtered by the show_* settings.
void DrawWorldItems(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::esp
