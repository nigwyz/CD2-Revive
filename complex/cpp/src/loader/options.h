#pragma once

#include <string>

namespace troy::loader {

enum class RunMode { Launch, Attach, Dump };

struct Options {
    RunMode mode = RunMode::Launch;
    std::string game_dir = "C:\\Creative Destruction\\CDRevive S18";
    std::string dll_path;      // default: <exe dir>\troy_overlay.dll
    std::string agent_dir;     // default: auto-detected (agent/ next to exe or repo root)
    unsigned int pid = 0;      // 0 = find client.exe
    int wait_seconds = 150;
    bool inject = true;        // false = agent only (no overlay DLL)
    bool upload_agent = true;
    std::string dump_kind = "all";
    std::string dump_dir;      // default: <exe dir>\dumps
};

bool ParseOptions(int argc, char** argv, Options& out);
void PrintUsage(const char* exe_name);

}  // namespace troy::loader
