#include "loader/game_process.h"

#include "common/log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <vector>

namespace troy::loader {
namespace {

std::wstring Widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring out(static_cast<size_t>(n > 0 ? n - 1 : 0), L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &out[0], n);
    return out;
}

}  // namespace

uint32_t StartClient(const std::string& game_dir, std::string* error) {
    const std::string exe = game_dir + "\\client.exe";
    std::wstring wexe = Widen(exe);
    std::wstring wdir = Widen(game_dir);

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    std::vector<wchar_t> cmd(wexe.begin(), wexe.end());
    cmd.push_back(L'\0');
    if (!CreateProcessW(wexe.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NEW_PROCESS_GROUP,
                        nullptr, wdir.c_str(), &si, &pi)) {
        const DWORD err = GetLastError();
        if (error) *error = "CreateProcess failed: " + std::to_string(err);
        TROY_LOG_ERR("proc", "CreateProcessW(%s) failed: %lu", exe.c_str(), err);
        return 0;
    }
    const uint32_t pid = static_cast<uint32_t>(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    TROY_LOG_INFO("proc", "client.exe started pid=%u", pid);
    return pid;
}

uint32_t FindProcessByName(const wchar_t* exe_name) {
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    uint32_t found = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exe_name) == 0) {
                found = static_cast<uint32_t>(pe.th32ProcessID);
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

}  // namespace troy::loader
