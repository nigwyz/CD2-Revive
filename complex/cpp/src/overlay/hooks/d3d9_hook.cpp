#include "overlay/hooks/d3d9_hook.h"

#include "MinHook.h"
#include "common/log.h"

#include <cstring>

namespace troy::hooks::d3d9 {
namespace {

constexpr int kResetVtableIndex = 16;
constexpr int kEndSceneVtableIndex = 42;

using EndSceneFn = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*);
using ResetFn = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);

EndSceneFn g_orig_end_scene = nullptr;
ResetFn g_orig_reset = nullptr;
bool g_mh_init = false;
bool g_installed = false;

EndSceneCallback g_on_end_scene = nullptr;
ResetCallback g_on_reset_before = nullptr;
ResetCallback g_on_reset_after = nullptr;

HRESULT STDMETHODCALLTYPE HookEndScene(IDirect3DDevice9* device) {
    // render BEFORE the real EndScene: inside BeginScene/EndScene is the only legal place for draw calls
    if (g_on_end_scene) g_on_end_scene(device);
    return g_orig_end_scene ? g_orig_end_scene(device) : D3D_OK;
}

HRESULT STDMETHODCALLTYPE HookReset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* params) {
    if (g_on_reset_before) g_on_reset_before(device);
    const HRESULT hr = g_orig_reset ? g_orig_reset(device, params) : D3D_OK;
    if (SUCCEEDED(hr) && g_on_reset_after) g_on_reset_after(device);
    return hr;
}

LRESULT CALLBACK DummyWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    return DefWindowProcA(hwnd, msg, wp, lp);
}

}  // namespace

void SetCallbacks(EndSceneCallback on_end_scene, ResetCallback on_reset_before, ResetCallback on_reset_after) {
    g_on_end_scene = on_end_scene;
    g_on_reset_before = on_reset_before;
    g_on_reset_after = on_reset_after;
}

bool Install() {
    if (g_installed) return true;

    HMODULE mod = GetModuleHandleA("d3d9.dll");
    if (!mod) mod = LoadLibraryA("d3d9.dll");
    if (!mod) {
        TROY_LOG_ERR("d3d9", "d3d9.dll not loaded");
        return false;
    }
    using Create9Fn = IDirect3D9*(WINAPI*)(UINT);
    auto create9 = reinterpret_cast<Create9Fn>(GetProcAddress(mod, "Direct3DCreate9"));
    if (!create9) {
        TROY_LOG_ERR("d3d9", "Direct3DCreate9 export not found");
        return false;
    }
    IDirect3D9* d3d = create9(D3D_SDK_VERSION);
    if (!d3d) {
        TROY_LOG_ERR("d3d9", "Direct3DCreate9 failed");
        return false;
    }

    WNDCLASSEXA wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DummyWndProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "TroyD3D9Dummy";
    RegisterClassExA(&wc);
    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "troy-dummy", WS_OVERLAPPEDWINDOW, 0, 0, 8, 8, nullptr,
                                nullptr, wc.hInstance, nullptr);

    D3DPRESENT_PARAMETERS pp;
    std::memset(&pp, 0, sizeof(pp));
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = D3DFMT_UNKNOWN;
    pp.BackBufferWidth = 8;
    pp.BackBufferHeight = 8;
    pp.hDeviceWindow = hwnd;

    IDirect3DDevice9* dev = nullptr;
    HRESULT hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
    if (FAILED(hr) || !dev) {
        TROY_LOG_WARN("d3d9", "HAL dummy device failed (0x%08lx), trying REF", static_cast<unsigned long>(hr));
        hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_REF, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
    }
    if (FAILED(hr) || !dev) {
        TROY_LOG_ERR("d3d9", "dummy device creation failed (0x%08lx)", static_cast<unsigned long>(hr));
        if (hwnd) DestroyWindow(hwnd);
        d3d->Release();
        return false;
    }

    // The vtable is located through the dummy device; the hooks are inline (MinHook) so they apply
    // to every device created by this d3d9 module, even when each device has its own vtable copy.
    void** vtable = *reinterpret_cast<void***>(dev);
    void* endscene_addr = vtable[kEndSceneVtableIndex];
    void* reset_addr = vtable[kResetVtableIndex];

    dev->Release();
    if (hwnd) DestroyWindow(hwnd);
    d3d->Release();

    if (!g_mh_init) {
        const MH_STATUS st = MH_Initialize();
        if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) {
            TROY_LOG_ERR("d3d9", "MH_Initialize failed: %d", static_cast<int>(st));
            return false;
        }
        g_mh_init = true;
    }

    MH_STATUS st = MH_CreateHook(endscene_addr, reinterpret_cast<void*>(&HookEndScene),
                                 reinterpret_cast<void**>(&g_orig_end_scene));
    if (st != MH_OK) {
        TROY_LOG_ERR("d3d9", "MH_CreateHook(EndScene) failed: %d", static_cast<int>(st));
        return false;
    }
    st = MH_CreateHook(reset_addr, reinterpret_cast<void*>(&HookReset), reinterpret_cast<void**>(&g_orig_reset));
    if (st != MH_OK) {
        TROY_LOG_ERR("d3d9", "MH_CreateHook(Reset) failed: %d", static_cast<int>(st));
        return false;
    }
    st = MH_EnableHook(endscene_addr);
    if (st != MH_OK) {
        TROY_LOG_ERR("d3d9", "MH_EnableHook(EndScene) failed: %d", static_cast<int>(st));
        return false;
    }
    st = MH_EnableHook(reset_addr);
    if (st != MH_OK) {
        TROY_LOG_ERR("d3d9", "MH_EnableHook(Reset) failed: %d", static_cast<int>(st));
        return false;
    }

    g_installed = true;
    TROY_LOG_INFO("d3d9", "EndScene=%p Reset=%p hooked (inline, MinHook)", endscene_addr, reset_addr);
    return true;
}

void Uninstall() {
    if (!g_installed) return;
    MH_DisableHook(MH_ALL_HOOKS);
    MH_RemoveHook(MH_ALL_HOOKS);
    if (g_mh_init) {
        MH_Uninitialize();
        g_mh_init = false;
    }
    g_installed = false;
    TROY_LOG_INFO("d3d9", "hooks removed");
}

bool Installed() { return g_installed; }

}  // namespace troy::hooks::d3d9
