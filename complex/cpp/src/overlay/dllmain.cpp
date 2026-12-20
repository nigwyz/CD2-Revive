#include "overlay/overlay.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {

HMODULE g_self = nullptr;

DWORD WINAPI InitThread(LPVOID) {
    troy::overlay::Start(g_self);
    return 0;
}

}  // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = instance;
        DisableThreadLibraryCalls(instance);
        // never do real work inside the loader lock
        HANDLE th = CreateThread(nullptr, 0, &InitThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    } else if (reason == DLL_PROCESS_DETACH) {
        troy::overlay::Stop();
    }
    return TRUE;
}
