#pragma once

#include <cstdint>

namespace troy::protocol {

// Localhost ports
constexpr uint16_t kConsolePort = 47777;   // CDRevive dev console (Python source in, stdout out)
constexpr uint16_t kBridgePort = 47778;    // agent <-> overlay JSON-lines bridge

// UI design space (the Cocos layer uses 1334x750; all bridge coordinates are normalized to it)
constexpr float kDesignWidth = 1334.0f;
constexpr float kDesignHeight = 750.0f;

// Line protocol message types
constexpr const char* kMsgFrame = "frame";
constexpr const char* kMsgSettings = "settings";
constexpr const char* kMsgInput = "input";
constexpr const char* kMsgAction = "action";
constexpr const char* kMsgDump = "dump";
constexpr const char* kMsgHello = "hello";

// Action names (overlay -> agent)
constexpr const char* kActionDump = "dump";
constexpr const char* kActionTeleport = "teleport";

// Virtual keys used by the overlay (GetAsyncKeyState)
constexpr int kVkLButton = 0x01;
constexpr int kVkBack = 0x08;
constexpr int kVkSpace = 0x20;
constexpr int kVkEnd = 0x23;
constexpr int kVkLeft = 0x25;
constexpr int kVkUp = 0x26;
constexpr int kVkRight = 0x27;
constexpr int kVkDown = 0x28;
constexpr int kVkInsert = 0x2D;
constexpr int kVk1 = 0x31;
constexpr int kVk4 = 0x34;
constexpr int kVkQ = 0x51;
constexpr int kVkE = 0x45;
constexpr int kVkJ = 0x4A;
constexpr int kVkF11 = 0x7A;
constexpr int kVkF12 = 0x7B;
constexpr int kVkXButton1 = 0x05;  // back side mouse button = default aim key

// Limits shared by both sides
constexpr int kMaxEntities = 128;
constexpr int kMaxItems = 64;
constexpr int kMaxHits = 32;

}  // namespace troy::protocol
