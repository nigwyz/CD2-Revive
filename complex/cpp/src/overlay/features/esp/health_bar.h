#pragma once

#include "overlay/render/canvas.h"

namespace troy::features::esp {

// HP bar above the ESP box (green > 50%, honey otherwise), drawn from hp/max_hp.
void DrawHealthBar(render::Canvas& cv, const float box[4], int hp, int max_hp);

}  // namespace troy::features::esp
