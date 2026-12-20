#pragma once

#include <d3d9.h>

namespace troy::render {

// Called from the EndScene hook: lazily creates ImGui (DX9 backend), renders one overlay frame.
void OnEndScene(IDirect3DDevice9* device);

// Called from the Reset hook around the real IDirect3DDevice9::Reset.
void OnResetBefore(IDirect3DDevice9* device);
void OnResetAfter(IDirect3DDevice9* device);

// Tears down ImGui (called on DLL_PROCESS_DETACH).
void Shutdown();

}  // namespace troy::render
