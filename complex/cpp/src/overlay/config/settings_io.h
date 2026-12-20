#pragma once

#include <string>

namespace troy::config {

class Store;

// Directory that contains the current module (loader exe or overlay dll).
void SetModuleDirectory(const std::string& dir);
std::string ModuleDirectory();

// Default settings path: <module dir>/settings.json
std::string DefaultSettingsPath();

bool LoadFile(Store& store, const std::string& path);
bool SaveFile(const Store& store, const std::string& path);

}  // namespace troy::config
