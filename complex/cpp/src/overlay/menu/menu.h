#pragma once

#include "overlay/render/canvas.h"

namespace troy::state {
struct Runtime;
}

namespace troy::menu {

// Keyboard navigation while the menu is open (Q/E/1-4 tabs, arrows, SPACE, BACKSPACE).
void HandleKeys(state::Runtime& rt);

// Draws the full keyboard-driven menu panel (design-space layout identical to the v24 DrawNode menu).
void Draw(const state::Runtime& rt, render::Canvas& cv);

}  // namespace troy::menu
