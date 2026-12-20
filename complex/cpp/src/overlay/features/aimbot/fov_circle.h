#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::aimbot {

// Aimbot FOV circle around the screen centre (radius = aim_fov_px in design units).
void DrawFovCircle(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::aimbot
