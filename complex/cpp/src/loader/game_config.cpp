#include "loader/game_config.h"

#include "common/log.h"
#include "nlohmann/json.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>

namespace troy::loader {

bool EnsureDevConsole(const std::string& config_path, bool* changed, std::string* error) {
    if (changed) *changed = false;
    std::ifstream in(config_path.c_str(), std::ios::binary);
    if (!in.is_open()) {
        if (error) *error = "config.json not found: " + config_path;
        TROY_LOG_ERR("cfg", "config not found: %s", config_path.c_str());
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    in.close();

    nlohmann::json doc;
    try {
        doc = nlohmann::json::parse(ss.str());
    } catch (const std::exception& ex) {
        if (error) *error = std::string("config parse error: ") + ex.what();
        TROY_LOG_ERR("cfg", "config parse error: %s", ex.what());
        return false;
    }
    if (!doc.is_object()) {
        if (error) *error = "config.json is not an object";
        return false;
    }
    if (doc.value("dev_console", false) == true) {
        TROY_LOG_INFO("cfg", "dev_console already enabled");
        return true;
    }

    const std::string backup = config_path + ".troy-bak";
    std::ifstream probe(backup.c_str());
    if (!probe.is_open()) {
        std::ofstream bak(backup.c_str(), std::ios::binary | std::ios::trunc);
        bak << ss.str();
        TROY_LOG_INFO("cfg", "backup written: %s", backup.c_str());
    }
    probe.close();

    doc["dev_console"] = true;
    std::ofstream out(config_path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        if (error) *error = "cannot write config.json";
        return false;
    }
    out << doc.dump(2);
    out.close();
    if (changed) *changed = true;
    TROY_LOG_INFO("cfg", "dev_console enabled in %s", config_path.c_str());
    return true;
}

}  // namespace troy::loader
