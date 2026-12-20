#pragma once

#include <d3d9.h>

namespace troy::hooks::d3d9 {

using EndSceneCallback = void (*)(IDirect3DDevice9* device);
using ResetCallback = void (*)(IDirect3DDevice9* device);

// Installs an IDirect3DDevice9 vtable hook (EndScene #42, Reset #16). Works with DXVK's d3d9.
// A hidden dummy device is created to locate the vtable; the patch then applies to every device
// created by the same d3d9 module (including devices created before the hook).
bool Install();
void Uninstall();
bool Installed();

void SetCallbacks(EndSceneCallback on_end_scene, ResetCallback on_reset_before, ResetCallback on_reset_after);

}  // namespace troy::hooks::d3d9
