// troy-selftest.exe: runs the entire overlay UI (ImGui + ESP + radar + menu + bridge + dumper)
// against a real D3D9 window and the synthetic mock agent - no CDRevive client required.
#include "common/log.h"
#include "common/protocol.h"
#include "common/version.h"
#include "mock_agent.h"
#include "overlay/hooks/d3d9_hook.h"
#include "overlay/overlay_frame.h"
#include "overlay/render/renderer.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <d3d9.h>
#include <string>
#include <thread>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {

using namespace troy;

void OnEndSceneThunk(IDirect3DDevice9* dev) { render::OnEndScene(dev); }
void OnResetBeforeThunk(IDirect3DDevice9* dev) { render::OnResetBefore(dev); }
void OnResetAfterThunk(IDirect3DDevice9* dev) { render::OnResetAfter(dev); }

std::string ExeDirectory() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string full(path);
    const size_t pos = full.find_last_of("\\/");
    return pos == std::string::npos ? "." : full.substr(0, pos);
}

std::string TempLogPath() {
    char buf[MAX_PATH] = {};
    const DWORD n = GetTempPathA(MAX_PATH, buf);
    std::string dir(buf, n);
    if (!dir.empty() && (dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
    dir += "\\troy-plus";
    CreateDirectoryA(dir.c_str(), nullptr);
    return dir + "\\selftest.log";
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

bool SaveBackBuffer(IDirect3DDevice9* dev, const std::string& path) {
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return false;
    D3DSURFACE_DESC desc;
    bb->GetDesc(&desc);
    IDirect3DSurface9* sys = nullptr;
    bool ok = false;
    if (SUCCEEDED(dev->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &sys,
                                                   nullptr)) && sys) {
        if (SUCCEEDED(dev->GetRenderTargetData(bb, sys))) {
            D3DLOCKED_RECT lr;
            if (SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
                FILE* fp = std::fopen(path.c_str(), "wb");
                if (fp) {
                    const int w = static_cast<int>(desc.Width), h = static_cast<int>(desc.Height);
                    const int row_bytes = w * 3;
                    const int pad = (4 - (row_bytes % 4)) % 4;
                    const int data_size = (row_bytes + pad) * h;
                    BITMAPFILEHEADER bfh;
                    std::memset(&bfh, 0, sizeof(bfh));
                    bfh.bfType = 0x4D42;
                    bfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
                    bfh.bfSize = bfh.bfOffBits + static_cast<DWORD>(data_size);
                    BITMAPINFOHEADER bih;
                    std::memset(&bih, 0, sizeof(bih));
                    bih.biSize = sizeof(bih);
                    bih.biWidth = w;
                    bih.biHeight = h;
                    bih.biPlanes = 1;
                    bih.biBitCount = 24;
                    bih.biCompression = BI_RGB;
                    bih.biSizeImage = static_cast<DWORD>(data_size);
                    std::fwrite(&bfh, 1, sizeof(bfh), fp);
                    std::fwrite(&bih, 1, sizeof(bih), fp);
                    std::vector<unsigned char> row(static_cast<size_t>(row_bytes + pad), 0);
                    for (int y = h - 1; y >= 0; --y) {
                        const unsigned char* src = static_cast<const unsigned char*>(lr.pBits) + y * lr.Pitch;
                        for (int x = 0; x < w; ++x) {
                            row[x * 3 + 0] = src[x * 4 + 0];
                            row[x * 3 + 1] = src[x * 4 + 1];
                            row[x * 3 + 2] = src[x * 4 + 2];
                        }
                        std::fwrite(row.data(), 1, row.size(), fp);
                    }
                    std::fclose(fp);
                    ok = true;
                }
                sys->UnlockRect();
            }
        }
        sys->Release();
    }
    bb->Release();
    return ok;
}

}  // namespace

int main() {
    const std::string exe_dir = ExeDirectory();
    log::Init(TempLogPath(), log::Level::Info);
    TROY_LOG_INFO("selftest", "%s v%s selftest starting (dir=%s)", TROY_NAME, TROY_VERSION, exe_dir.c_str());

    // ---- window + D3D9 device ----
    WNDCLASSEXA wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "TroySelfTestWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExA(&wc);
    int shot_w = 1400, shot_h = 1000;
    if (const char* sz = std::getenv("TROY_SHOT_SIZE")) {
        int ww = 0, hh = 0;
        if (std::sscanf(sz, "%dx%d", &ww, &hh) == 2 && ww >= 640 && hh >= 480) {
            shot_w = ww;
            shot_h = hh;
        }
    }
    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "TROY+ selftest - synthetic agent (no client.exe)",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, 20, 20, shot_w + 32, shot_h + 39, nullptr, nullptr,
                                wc.hInstance, nullptr);
    if (!hwnd) {
        std::printf("[-] CreateWindow failed\n");
        return 2;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    HMODULE d3d_mod = LoadLibraryA("d3d9.dll");
    if (!d3d_mod) {
        std::printf("[-] d3d9.dll not available\n");
        return 3;
    }
    using Create9Fn = IDirect3D9*(WINAPI*)(UINT);
    auto create9 = reinterpret_cast<Create9Fn>(GetProcAddress(d3d_mod, "Direct3DCreate9"));
    IDirect3D9* d3d = create9 ? create9(D3D_SDK_VERSION) : nullptr;
    if (!d3d) {
        std::printf("[-] Direct3DCreate9 failed\n");
        return 3;
    }
    D3DPRESENT_PARAMETERS pp;
    std::memset(&pp, 0, sizeof(pp));
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = D3DFMT_UNKNOWN;
    pp.BackBufferWidth = static_cast<UINT>(shot_w);
    pp.BackBufferHeight = static_cast<UINT>(shot_h);
    pp.hDeviceWindow = hwnd;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    IDirect3DDevice9* dev = nullptr;
    HRESULT hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
    if (FAILED(hr) || !dev) {
        TROY_LOG_WARN("selftest", "HAL device failed (0x%08lx), trying REF", static_cast<unsigned long>(hr));
        hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_REF, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
    }
    if (FAILED(hr) || !dev) {
        std::printf("[-] D3D9 CreateDevice failed (0x%08lx)\n", static_cast<unsigned long>(hr));
        TROY_LOG_ERR("selftest", "CreateDevice failed 0x%08lx", static_cast<unsigned long>(hr));
        return 4;
    }
    std::printf("[+] D3D9 device ready - starting overlay core\n");

    // ---- overlay core (same code path as troy_overlay.dll) ----
    overlay::InitCore(exe_dir, true);
    auto& rt = state::Get();
    // showcase settings for the selftest (in memory only): boxes on, FOV ring on, all markers on
    rt.settings.SetBool("show_box", true, false);
    rt.settings.SetBool("box_fill", true, false);
    rt.settings.SetBool("show_fov_circle", true, false);
    rt.settings.SetBool("show_edge", true, false);
    rt.settings.SetBool("show_chest", true, false);
    rt.settings.SetBool("show_airdrop", true, false);
    rt.settings.SetFloat("aim_fov_px", 120.0f, false);
    rt.settings.SetBool("radar", true, false);
    rt.settings.SetBool("hit_log", true, false);

    overlay::StartBridge(47778);
    hooks::d3d9::SetCallbacks(&OnEndSceneThunk, &OnResetBeforeThunk, &OnResetAfterThunk);
    if (!hooks::d3d9::Install()) {
        TROY_LOG_ERR("selftest", "D3D9 hook install failed");
        std::printf("[-] D3D9 hook install failed\n");
        return 5;
    }
    selftest::StartMockAgent(47778, 60.0f);
    void** real_vt = *reinterpret_cast<void***>(dev);
    TROY_LOG_INFO("selftest", "device vtable=%p slot42=%p slot16=%p", static_cast<void*>(real_vt), real_vt[42], real_vt[16]);
    TROY_LOG_INFO("selftest", "palette fill=0x%08lx honey=0x%08lx enemy_vis=0x%08lx", static_cast<unsigned long>(render::P().fill),
                  static_cast<unsigned long>(render::P().honey), static_cast<unsigned long>(render::P().enemy_vis));
    std::printf("[+] hooks installed, mock agent streaming; running 17 s scenario\n");
    TROY_LOG_INFO("selftest", "scenario start");

    const auto t0 = std::chrono::steady_clock::now();
    bool done = false;
    MSG msg;
    double next_menu_change = 1.0;
    double step_start = 0.0;
    int step = 0;
    bool shot_taken[8] = {false, false, false, false, false, false, false, false};
    const char* shot_dir = std::getenv("TROY_SHOT_DIR");
    while (!done) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) done = true;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (done) break;
        const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        // scripted menu showcase: one tab every 3s (tabs 0..6), then closed
        if (elapsed >= next_menu_change) {
            ++step;
            step_start = elapsed;
            next_menu_change += 3.0;
            if (step >= 1 && step <= 7) overlay::SelfTestSetMenu(true, step - 1);
            else if (step == 8) overlay::SelfTestSetMenu(false, 0);
            else if (step == 9) done = true;
            TROY_LOG_INFO("selftest", "scenario step %d at %.1fs (menu=%d tab=%d)", step, elapsed,
                      rt.menu_open ? 1 : 0, rt.menu_tab);
        }
        if (elapsed > 29.0) done = true;

        // normal game-like render pass: our EndScene detour draws the overlay inside EndScene
        dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(28, 40, 58), 1.0f, 0);
        dev->BeginScene();
        dev->EndScene();
        if (shot_dir && step >= 1 && step <= 7 && !shot_taken[step - 1] && elapsed - step_start >= 1.2) {
            SaveBackBuffer(dev, std::string(shot_dir) + "\\tab" + std::to_string(step - 1) + ".bmp");
            shot_taken[step - 1] = true;
        }
        dev->Present(nullptr, nullptr, nullptr, nullptr);
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }

    const auto rendered = rt.frames;
    const auto received = rt.bridge.FramesReceived();
    const auto parse_errors = rt.bridge.ParseErrors();
    const int errors = static_cast<int>(rt.settings.GetInt("x", 0));
    (void)errors;
    TROY_LOG_INFO("selftest", "scenario done: rendered_frames=%llu esp_snapshots=%llu parse_errors=%llu",
              rendered, received, parse_errors);

    selftest::StopMockAgent();
    hooks::d3d9::Uninstall();
    render::Shutdown();
    overlay::StopCore();
    dev->Release();
    d3d->Release();
    DestroyWindow(hwnd);

    const bool ok = rendered > 100 && received > 50 && parse_errors == 0;
    std::printf("[%s] rendered_frames=%llu esp_snapshots=%llu parse_errors=%llu\n", ok ? "+" : "-",
                rendered, received, parse_errors);
    TROY_LOG_INFO("selftest", "result: %s", ok ? "PASS" : "FAIL");
    log::Close();
    return ok ? 0 : 6;
}
