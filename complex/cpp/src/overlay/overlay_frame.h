#pragma once

#include <string>

namespace troy::overlay {

// Loads defaults + settings, binds the dumper to the bridge. Call once at startup.
void InitCore(const std::string& module_dir, bool selftest);
void StartBridge(unsigned short port = 47778);
void StopCore();

// One overlay UI frame: polls input, handles hotkeys, syncs commands to the agent and draws everything.
void DrawUiFrame();

// Incoming non-frame line from the bridge (e.g. dump payloads).
void HandleBridgeMessage(const std::string& line);

// Selftest hooks (used by troy-selftest.exe, no physical input needed).
void SelfTestSetMenu(bool open, int tab);
void SelfTestSetPanic(bool panic);
void SelfTestSetAimLock(int target_id, bool active);
void SelfTestRequestDump(const std::string& kind);

}  // namespace troy::overlay
