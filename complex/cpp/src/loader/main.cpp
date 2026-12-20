#include "common/log.h"
#include "common/protocol.h"
#include "common/version.h"
#include "loader/agent_package.h"
#include "loader/console_client.h"
#include "loader/game_config.h"
#include "loader/game_process.h"
#include "loader/injector.h"
#include "loader/options.h"

#include <cstdio>
#include <string>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {

using namespace troy;

std::string ExeDirectory() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string full(path);
    const size_t pos = full.find_last_of("\\/");
    return pos == std::string::npos ? "." : full.substr(0, pos);
}

std::string TempDir() {
    char buf[MAX_PATH] = {};
    const DWORD n = GetTempPathA(MAX_PATH, buf);
    std::string dir(buf, n);
    if (!dir.empty() && (dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
    return dir + "\\troy-plus";
}

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\n' || s[a] == '\r' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\n' || s[b - 1] == '\r' || s[b - 1] == '\t')) --b;
    return s.substr(a, b - a);
}

}  // namespace

int main(int argc, char** argv) {
    loader::Options opt;
    if (!loader::ParseOptions(argc, argv, opt)) {
        loader::PrintUsage(argv[0]);
        return 1;
    }

    const std::string exe_dir = ExeDirectory();
    const std::string tmp = TempDir();
    CreateDirectoryA(tmp.c_str(), nullptr);
    log::Init(tmp + "\\loader.log", log::Level::Info);

    std::printf("%s v%s loader\n", TROY_NAME, TROY_VERSION);
    TROY_LOG_INFO("loader", "start mode=%d exe_dir=%s", static_cast<int>(opt.mode), exe_dir.c_str());

    const std::string agent_dir = opt.agent_dir.empty() ? loader::FindAgentDir(exe_dir) : opt.agent_dir;
    const std::string dll_path = opt.dll_path.empty() ? exe_dir + "\\troy_overlay.dll" : opt.dll_path;
    const std::string dumps_dir = opt.dump_dir.empty() ? exe_dir + "\\dumps" : opt.dump_dir;

    uint32_t pid = opt.pid;
    loader::ConsoleClient console;

    if (opt.mode == loader::RunMode::Launch) {
        const std::string cfg = opt.game_dir + "\\Documents\\cdrevive\\config.json";
        bool changed = false;
        std::string err;
        if (!loader::EnsureDevConsole(cfg, &changed, &err)) {
            std::printf("[-] config: %s\n", err.c_str());
            return 2;
        }
        std::printf("[*] dev_console: %s\n", changed ? "enabled (config.json backed up)" : "already enabled");

        pid = loader::StartClient(opt.game_dir, &err);
        if (pid == 0) {
            std::printf("[-] could not start client.exe: %s\n", err.c_str());
            return 3;
        }
        std::printf("[*] client.exe started (pid %u), waiting for dev console 127.0.0.1:%u ...\n", pid,
                    static_cast<unsigned>(protocol::kConsolePort));
        if (!loader::WaitForConsole(protocol::kConsolePort, opt.wait_seconds, console)) {
            std::printf("[-] dev console did not answer within %d s\n", opt.wait_seconds);
            return 4;
        }
        std::printf("[+] dev console ready\n");
    } else {
        if (pid == 0) pid = loader::FindProcessByName(L"client.exe");
        if (!console.Connect(protocol::kConsolePort, 1500)) {
            std::printf("[-] cannot reach dev console on 127.0.0.1:%u (start the game with --launch)\n",
                        static_cast<unsigned>(protocol::kConsolePort));
            return 4;
        }
        std::printf("[+] attached to running game (pid %u)\n", pid);
    }

    if (opt.mode == loader::RunMode::Dump) {
        const std::string out = console.Exec(loader::AgentPackage::BuildDumpSnippet(dumps_dir, opt.dump_kind), 30000);
        std::printf("%s\n", Trim(out).c_str());
        const bool ok = out.find("TROY_DUMP") != std::string::npos && out.find("fail") == std::string::npos;
        return ok ? 0 : 5;
    }

    if (opt.upload_agent) {
        loader::AgentPackage pkg;
        if (!pkg.Scan(agent_dir)) {
            std::printf("[-] agent package not found in %s\n", agent_dir.c_str());
            return 6;
        }
        int ok = 0;
        for (const auto& m : pkg.Modules()) {
            const std::string reply = console.Exec(loader::AgentPackage::BuildModuleSnippet(m), 8000);
            if (reply.find("TROYMOD " + m.name + " ok") != std::string::npos) {
                ++ok;
            } else {
                std::printf("[-] module %s failed:\n%s\n", m.name.c_str(), Trim(reply).c_str());
            }
        }
        std::printf("[*] agent modules uploaded: %d/%d\n", ok, static_cast<int>(pkg.Modules().size()));
        const std::string start = console.Exec(loader::AgentPackage::BuildStartSnippet(), 10000);
        std::printf("[*] agent start: %s\n", Trim(start).c_str());
        if (start.find("TROY_START ok") == std::string::npos) {
            std::printf("[-] agent did not start (see output above)\n");
            return 7;
        }
    }

    if (opt.inject) {
        std::string err;
        if (!loader::InjectDll(pid, dll_path, nullptr, &err)) {
            std::printf("[-] overlay injection failed: %s\n", err.c_str());
            return 8;
        }
        std::printf("[+] overlay injected into pid %u\n", pid);
    }

    std::printf("[+] TROY+ ready.  J = menu, back side mouse button = aim, END = panic.  Logs: %%TEMP%%\\troy-plus\\\n");
    return 0;
}
