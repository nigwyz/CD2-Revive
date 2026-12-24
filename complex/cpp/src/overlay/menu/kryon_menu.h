#pragma once

namespace troy::config {
class Store;
}

namespace troy::state {
struct Runtime;
}

namespace troy::menu {

// Extra settings used by the Kryon-style menu (added next to the schema defaults, existing keys are kept).
void RegisterKryonDefaults(config::Store& s);

// Pushes the menu's controlled values into the real TROY engine keys (called once after settings load).
void SyncInitial(state::Runtime& rt);

// Registers the IBM Plex Sans fonts with the ImGui atlas (call before ImGui::NewFrame).
void EnsureFonts();

// Feeds the OS cursor position / buttons to ImGui while the menu is open (call before NewFrame).
void FeedMouse();

// Draws the Kryon-style ImGui menu (7 tabs + modals).
void DrawKryon(state::Runtime& rt);

}  // namespace troy::menu
