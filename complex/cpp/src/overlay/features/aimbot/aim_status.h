#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::features::aimbot {

// Compact aim-assist readout under the status bar while the agent is locked on a target:
// "LOCK #8992  75m  dy +0.02  dp -0.01  lead 0.00s  ticks 1234".
void DrawAimStatus(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::features::aimbot
