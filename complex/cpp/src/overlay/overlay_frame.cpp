#include "overlay/overlay_frame.h"

#include "common/log.h"
#include "common/protocol.h"
#include "dumper/dumper.h"
#include "overlay/bridge/command.h"
#include "overlay/config/defaults.h"
#include "overlay/config/settings_io.h"
#include "overlay/features/aimbot/aim_status.h"
#include "overlay/features/aimbot/fov_circle.h"
#include "overlay/features/esp/esp.h"
#include "overlay/features/misc/status_bar.h"
#include "overlay/features/radar/radar.h"
#include "overlay/input/hotkeys.h"
#include "overlay/menu/kryon_menu.h"
#include "overlay/menu/menu.h"
#include "overlay/render/canvas.h"
#include "overlay/render/style.h"
#include "overlay/state.h"
#include "imgui.h"

#include <chrono>

namespace troy::overlay {
namespace {

double NowEpoch() {
    using namespace std::chrono;
    return duration_cast<duration<double>>(system_clock::now().time_since_epoch()).count();
}

void OnBridgeMessageThunk(const std::string& line) { HandleBridgeMessage(line); }

}  // namespace

void InitCore(const std::string& module_dir, bool selftest) {
    auto& rt = state::Get();
    config::SetModuleDirectory(module_dir);
    rt.settings_path = module_dir + (selftest ? "\\troy-selftest-settings.json" : "\\settings.json");
    rt.dumps_dir = module_dir + "\\dumps";
    config::RegisterDefaults(rt.settings);
    menu::RegisterKryonDefaults(rt.settings);
    config::LoadFile(rt.settings, rt.settings_path);
    menu::SyncInitial(rt);
    render::UpdatePalette(rt.settings);
    rt.dumper.SetBridge(&rt.bridge);
    rt.dumper.SetOutputDir(rt.dumps_dir);
    rt.bridge.SetMessageHandler(&OnBridgeMessageThunk);
    TROY_LOG_INFO("core", "init done - %u settings, settings_path=%s",
                  static_cast<unsigned>(rt.settings.All().size()), rt.settings_path.c_str());
}

void StartBridge(unsigned short port) { state::Get().bridge.Start(port); }

void StopCore() {
    auto& rt = state::Get();
    rt.bridge.Stop();
}

void HandleBridgeMessage(const std::string& line) {
    auto& rt = state::Get();
    if (line.find("\"dump\"") != std::string::npos) {
        rt.dumper.HandleMessage(line);
    }
}

void DrawUiFrame() {
    auto& rt = state::Get();
    rt.now = NowEpoch();
    input::Poll();

    bridge::Snapshot snap;
    if (rt.bridge.GetSnapshot(snap)) {
        rt.snapshot = std::move(snap);
    }
    rt.last_frame_ts = rt.bridge.LastFrameTime();

    render::UpdatePalette(rt.settings);
    auto& s = rt.settings;

    // ---- global hotkeys ----
    const int menu_vk = s.GetInt("menu_key", protocol::kVkJ);
    const int panic_vk = s.GetInt("panic_key", protocol::kVkEnd);
    const int save_vk = s.GetInt("save_key", protocol::kVkF11);
    const int load_vk = s.GetInt("load_key", protocol::kVkF12);
    if (input::WasPressed(panic_vk)) {
        rt.panic = !rt.panic;
        if (rt.panic) rt.menu_open = false;
        TROY_LOG_INFO("hotkey", "panic=%s", rt.panic ? "on" : "off");
    }
#ifndef TROY_SIMPLE
    if (input::WasPressed(menu_vk)) {
        rt.menu_open = !rt.menu_open;
        TROY_LOG_INFO("hotkey", "menu_open=%s", rt.menu_open ? "true" : "false");
    }
#else
    (void)menu_vk;
    rt.menu_open = false;
#endif
    if (input::WasPressed(save_vk) && !rt.settings_path.empty()) {
        config::SaveFile(s, rt.settings_path);
    }
    if (input::WasPressed(load_vk) && !rt.settings_path.empty()) {
        if (config::LoadFile(s, rt.settings_path)) s.MarkDirty();
    }

    rt.aim_down = input::IsDown(s.GetInt("aim_hotkey", protocol::kVkXButton1));

    // ---- agent synchronisation ----
    if (rt.bridge.Connected()) {
        if (!rt.agent_was_connected || s.Dirty() || !rt.settings_sent_once) {
            rt.bridge.SendLine(bridge::BuildSettingsCommand(s));
            s.ClearDirty();
            rt.settings_sent_once = true;
        }
        rt.bridge.SendLine(bridge::BuildInputCommand(rt.aim_down, rt.Hidden()));
        if (rt.teleport_requested) {
            rt.bridge.SendLine(bridge::BuildTeleportCommand(s.GetFloat("teleport_dist", 15.0f)));
            rt.teleport_requested = false;
        }
        if (!rt.pending_dump.empty()) {
            rt.dumper.Request(rt.pending_dump);
            rt.pending_dump.clear();
        }
    }
    rt.agent_was_connected = rt.bridge.Connected();

    // ---- draw ----
    const ImGuiIO& io = ImGui::GetIO();
    render::Canvas cv{ImGui::GetBackgroundDrawList(), io.DisplaySize.x, io.DisplaySize.y};
    if (!rt.Hidden() && cv.Valid()) {
        features::esp::Draw(rt, cv);
        features::radar::Draw(rt, cv);
        features::aimbot::DrawFovCircle(rt, cv);
        features::aimbot::DrawAimStatus(rt, cv);
        features::misc::DrawStatusBar(rt, cv);
#ifndef TROY_SIMPLE
        if (rt.menu_open) menu::DrawKryon(rt);
#endif
    }
    rt.frames++;
}

void SelfTestSetMenu(bool open, int tab) {
    auto& rt = state::Get();
    rt.menu_open = open;
    if (tab >= 0) {
        rt.menu_tab = tab % 7;
        rt.menu_idx = 0;
    }
}

void SelfTestSetPanic(bool panic) {
    auto& rt = state::Get();
    rt.panic = panic;
    if (panic) rt.menu_open = false;
}

void SelfTestSetAimLock(int target_id, bool active) {
    auto& rt = state::Get();
    rt.snapshot.aim_active = active;
    rt.snapshot.aim_target = target_id;
    rt.snapshot.aim_ticks += 37;
    rt.snapshot.aim_dyaw_deg = 0.02f;
    rt.snapshot.aim_dpitch_deg = -0.01f;
}

void SelfTestRequestDump(const std::string& kind) { state::Get().pending_dump = kind; }

}  // namespace troy::overlay
