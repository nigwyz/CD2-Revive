#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::radar {

// Draws the circular radar: background disc, range rings, view cone, entity dots with height
// chevrons + facing ticks (adv UAV) and the local player dot at the centre.
void Draw(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::radar
