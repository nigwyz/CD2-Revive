#include "loader/injector.h"

#include "common/log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace troy::loader {
namespace {

std::wstring Widen(const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring out(static_cast<size_t>(n > 0 ? n - 1 : 0), L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &out[0], n);
    return out;
}

}  // namespace

bool InjectDll(uint32_t pid, const std::string& dll_path, uintptr_t* module_base, std::string* error) {
    if (module_base) *module_base = 0;
    const std::wstring wpath = Widen(dll_path);
    if (GetFileAttributesW(wpath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        if (error) *error = "DLL not found: " + dll_path;
        TROY_LOG_ERR("inject", "DLL not found: %s", dll_path.c_str());
        return false;
    }

    HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION |
                                  PROCESS_VM_WRITE | PROCESS_VM_READ,
                              FALSE, pid);
    if (!proc) {
        const DWORD err = GetLastError();
        if (error) *error = "OpenProcess failed: " + std::to_string(err);
        TROY_LOG_ERR("inject", "OpenProcess(%u) failed: %lu", pid, err);
        return false;
    }

    const SIZE_T bytes = (wpath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        if (error) *error = "VirtualAllocEx failed";
        CloseHandle(proc);
        return false;
    }
    if (!WriteProcessMemory(proc, remote, wpath.c_str(), bytes, nullptr)) {
        if (error) *error = "WriteProcessMemory failed";
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto load_lib = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(k32, "LoadLibraryW"));
    if (!load_lib) {
        if (error) *error = "LoadLibraryW address not found";
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    HANDLE th = CreateRemoteThread(proc, nullptr, 0, load_lib, remote, 0, nullptr);
    if (!th) {
        const DWORD err = GetLastError();
        if (error) *error = "CreateRemoteThread failed: " + std::to_string(err);
        TROY_LOG_ERR("inject", "CreateRemoteThread failed: %lu", err);
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }
    WaitForSingleObject(th, 5000);
    DWORD exit_code = 0;
    GetExitCodeThread(th, &exit_code);
    CloseHandle(th);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);

    if (exit_code == 0) {
        if (error) *error = "LoadLibraryW returned NULL (architecture mismatch or missing dependency?)";
        TROY_LOG_ERR("inject", "remote LoadLibraryW returned 0");
        return false;
    }
    if (module_base) *module_base = static_cast<uintptr_t>(exit_code);
    TROY_LOG_INFO("inject", "loaded %s into pid=%u (base=0x%lx)", dll_path.c_str(), pid, static_cast<unsigned long>(exit_code));
    return true;
}

}  // namespace troy::loader
