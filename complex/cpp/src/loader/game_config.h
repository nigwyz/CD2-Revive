#pragma once

#include <string>

namespace troy::loader {

// Ensures "dev_console": true in Documents\cdrevive\config.json (the launcher resets it on every
// launch). Backs up the original as config.json.troy-bak and preserves every other field.
bool EnsureDevConsole(const std::string& config_path, bool* changed, std::string* error = nullptr);

}  // namespace troy::loader
