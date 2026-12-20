#include "overlay/input/hotkeys.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace troy::input {
namespace {

bool g_down[256] = {};
bool g_prev[256] = {};
bool g_forced[256] = {};

}  // namespace

void Poll() {
    for (int vk = 0; vk < 256; ++vk) {
        g_prev[vk] = g_down[vk];
    }
    for (int vk = 1; vk < 256; ++vk) {
        if (g_forced[vk]) {
            g_down[vk] = true;
            continue;
        }
        g_down[vk] = (GetAsyncKeyState(vk) & 0x8000) != 0;
    }
}

bool IsDown(int vk) {
    if (vk <= 0 || vk > 255) return false;
    return g_down[vk];
}

bool WasPressed(int vk) {
    if (vk <= 0 || vk > 255) return false;
    return g_down[vk] && !g_prev[vk];
}

bool WasReleased(int vk) {
    if (vk <= 0 || vk > 255) return false;
    return !g_down[vk] && g_prev[vk];
}

void SelfTestSetKey(int vk, bool down) {
    if (vk <= 0 || vk > 255) return;
    g_forced[vk] = down;
    if (down) g_down[vk] = true;
    else g_down[vk] = false;
}

void SelfTestClear() {
    for (int vk = 0; vk < 256; ++vk) g_forced[vk] = false;
}

}  // namespace troy::input
