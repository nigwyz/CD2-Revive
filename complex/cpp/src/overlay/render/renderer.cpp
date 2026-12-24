#include "overlay/render/renderer.h"

#include "common/log.h"
#include "overlay/menu/kryon_menu.h"
#include "overlay/overlay_frame.h"
#include "overlay/state.h"
#include "imgui.h"
#include "imgui_impl_dx9.h"

#include <windows.h>

namespace troy::render {
namespace {

bool g_ready = false;
bool g_in_frame = false;
LARGE_INTEGER g_freq = {};
LARGE_INTEGER g_last = {};

void EnsureInit(IDirect3DDevice9* device) {
    if (ImGui::GetCurrentContext() == nullptr) {
        ImGui::CreateContext();
    }
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.MouseDrawCursor = false;
    ImGui_ImplDX9_Init(device);
    troy::menu::EnsureFonts();
    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_last);
    g_ready = true;
    TROY_LOG_INFO("render", "ImGui DX9 initialised (device=%p)", static_cast<void*>(device));
}

}  // namespace

void OnEndScene(IDirect3DDevice9* device) {
    if (!device || g_in_frame) return;
    g_in_frame = true;
    try {
        if (!g_ready) EnsureInit(device);

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        float dt = 0.016f;
        if (g_freq.QuadPart > 0) {
            dt = static_cast<float>(static_cast<double>(now.QuadPart - g_last.QuadPart) / static_cast<double>(g_freq.QuadPart));
        }
        g_last = now;
        if (dt < 0.001f) dt = 0.001f;
        if (dt > 0.25f) dt = 0.25f;

        ImGuiIO& io = ImGui::GetIO();
        io.DeltaTime = dt;
        D3DVIEWPORT9 vp;
        if (SUCCEEDED(device->GetViewport(&vp)) && vp.Width > 1 && vp.Height > 1) {
            io.DisplaySize = ImVec2(static_cast<float>(vp.Width), static_cast<float>(vp.Height));
        }

        if (troy::state::Get().menu_open) troy::menu::FeedMouse();
        ImGui_ImplDX9_NewFrame();
        ImGui::NewFrame();
        troy::overlay::DrawUiFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    } catch (...) {
        TROY_LOG_ERR("render", "exception during overlay frame");
    }
    g_in_frame = false;
}

void OnResetBefore(IDirect3DDevice9* device) {
    if (!g_ready) return;
    try {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    } catch (...) {
    }
}

void OnResetAfter(IDirect3DDevice9* device) {
    if (!g_ready) return;
    try {
        ImGui_ImplDX9_CreateDeviceObjects();
    } catch (...) {
    }
}

void Shutdown() {
    if (!g_ready) return;
    try {
        ImGui_ImplDX9_Shutdown();
        ImGui::DestroyContext();
    } catch (...) {
    }
    g_ready = false;
}

}  // namespace troy::render
