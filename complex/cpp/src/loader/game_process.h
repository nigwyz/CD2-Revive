#pragma once

#include <cstdint>
#include <string>

namespace troy::loader {

// Starts <game_dir>\client.exe with the game folder as working directory (equivalent to the
// launcher's Play button, but without rewriting config.json).
uint32_t StartClient(const std::string& game_dir, std::string* error = nullptr);

// Finds the first running process with the given executable name (e.g. L"client.exe").
uint32_t FindProcessByName(const wchar_t* exe_name);

}  // namespace troy::loader
