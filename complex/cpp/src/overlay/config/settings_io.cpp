#include "overlay/config/settings_io.h"

#include "common/log.h"
#include "overlay/config/settings.h"

#include <fstream>
#include <sstream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace troy::config {
namespace {
std::string g_module_dir;
}

void SetModuleDirectory(const std::string& dir) { g_module_dir = dir; }

std::string ModuleDirectory() { return g_module_dir; }

std::string DefaultSettingsPath() {
    if (g_module_dir.empty()) return "settings.json";
    return g_module_dir + "\\settings.json";
}

bool LoadFile(Store& store, const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in.is_open()) {
        TROY_LOG_INFO("config", "settings file not found: %s (using defaults)", path.c_str());
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    const bool ok = store.FromJsonString(ss.str());
    TROY_LOG_INFO("config", "settings loaded from %s: %s", path.c_str(), ok ? "ok" : "parse error");
    return ok;
}

bool SaveFile(const Store& store, const std::string& path) {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        TROY_LOG_ERR("config", "cannot write settings file: %s", path.c_str());
        return false;
    }
    out << store.ToJsonString();
    out.close();
    TROY_LOG_INFO("config", "settings saved to %s", path.c_str());
    return true;
}

}  // namespace troy::config
