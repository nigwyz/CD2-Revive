#include "loader/options.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace troy::loader {

void PrintUsage(const char* exe_name) {
    std::printf(
        "TROY+ loader - launches CDRevive with the overlay + in-game agent\n"
        "\n"
        "Usage: %s [options]\n"
        "  --launch              enable dev console, start client.exe, upload agent, inject overlay (default)\n"
        "  --attach              attach to an already running client (dev console must be enabled)\n"
        "  --dump [kind]         ask the running agent for a table dump (weapons|entities|sockets|camera|all)\n"
        "  --game-dir <path>     CDRevive S18 folder (default: C:\\Creative Destruction\\CDRevive S18)\n"
        "  --dll <path>          overlay DLL (default: <exe dir>\\troy_overlay.dll)\n"
        "  --agent-dir <path>    agent package folder (default: auto-detect)\n"
        "  --pid <n>             target process id (default: first client.exe)\n"
        "  --wait <sec>          console/process wait timeout (default: 150)\n"
        "  --no-agent            do not upload the Python agent\n"
        "  --no-inject           do not inject the overlay DLL (agent only)\n"
        "  --dump-dir <path>     output folder for dumps (default: <exe dir>\\dumps)\n"
        "  -h, --help            this help\n",
        exe_name);
}

bool ParseOptions(int argc, char** argv, Options& out) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto need_value = [&](std::string& dst) -> bool {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "missing value for %s\n", arg.c_str());
                return false;
            }
            dst = argv[++i];
            return true;
        };
        if (arg == "-h" || arg == "--help") {
            return false;
        } else if (arg == "--launch") {
            out.mode = RunMode::Launch;
        } else if (arg == "--attach") {
            out.mode = RunMode::Attach;
        } else if (arg == "--dump") {
            out.mode = RunMode::Dump;
            out.dump_kind = "all";
            if (i + 1 < argc && argv[i + 1][0] != '-') out.dump_kind = argv[++i];
        } else if (arg == "--game-dir") {
            if (!need_value(out.game_dir)) return false;
        } else if (arg == "--dll") {
            if (!need_value(out.dll_path)) return false;
        } else if (arg == "--agent-dir") {
            if (!need_value(out.agent_dir)) return false;
        } else if (arg == "--pid") {
            std::string v;
            if (!need_value(v)) return false;
            out.pid = static_cast<unsigned int>(std::strtoul(v.c_str(), nullptr, 10));
        } else if (arg == "--wait") {
            std::string v;
            if (!need_value(v)) return false;
            out.wait_seconds = std::atoi(v.c_str());
        } else if (arg == "--no-agent") {
            out.upload_agent = false;
        } else if (arg == "--no-inject") {
            out.inject = false;
        } else if (arg == "--dump-dir") {
            if (!need_value(out.dump_dir)) return false;
        } else {
            std::fprintf(stderr, "unknown option: %s\n", arg.c_str());
            return false;
        }
    }
    return true;
}

}  // namespace troy::loader
