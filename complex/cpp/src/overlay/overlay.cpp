#include "overlay/overlay.h"

#include "common/log.h"
#include "overlay/hooks/d3d9_hook.h"
#include "overlay/overlay_frame.h"
#include "overlay/render/renderer.h"
#include "overlay/state.h"

#include <string>

namespace troy::overlay {
namespace {

void OnEndSceneThunk(IDirect3DDevice9* device) { render::OnEndScene(device); }
void OnResetBeforeThunk(IDirect3DDevice9* device) { render::OnResetBefore(device); }
void OnResetAfterThunk(IDirect3DDevice9* device) { render::OnResetAfter(device); }

std::string ModuleDir(HMODULE self) {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(self, path, MAX_PATH);
    std::string full(path);
    const size_t pos = full.find_last_of("\\/");
    return pos == std::string::npos ? std::string(".") : full.substr(0, pos);
}

std::string TempDir() {
    char buf[MAX_PATH] = {};
    const DWORD n = GetTempPathA(MAX_PATH, buf);
    std::string dir(buf, n);
    if (!dir.empty() && (dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
    return dir + "\\troy-plus";
}

void EnsureDir(const std::string& dir) { CreateDirectoryA(dir.c_str(), nullptr); }

}  // namespace

void Start(HMODULE self) {
    const std::string dir = ModuleDir(self);
    const std::string tmp = TempDir();
    EnsureDir(tmp);
    log::Init(tmp + "\\overlay.log", log::Level::Info);
    TROY_LOG_INFO("overlay", "starting from %s", dir.c_str());

    InitCore(dir, false);
    EnsureDir(state::Get().dumps_dir);
    StartBridge(47778);

    hooks::d3d9::SetCallbacks(&OnEndSceneThunk, &OnResetBeforeThunk, &OnResetAfterThunk);
    if (!hooks::d3d9::Install()) {
        TROY_LOG_ERR("overlay", "D3D9 hook installation failed - overlay inactive");
    } else {
        TROY_LOG_INFO("overlay", "ready - waiting for first EndScene");
    }
}

void Stop() {
    hooks::d3d9::Uninstall();
    render::Shutdown();
    StopCore();
    TROY_LOG_INFO("overlay", "stopped");
    log::Close();
}

}  // namespace troy::overlay
