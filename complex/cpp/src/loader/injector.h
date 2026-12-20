#pragma once

#include <cstdint>
#include <string>

namespace troy::loader {

// Classic CreateRemoteThread + LoadLibraryW injection. Returns true on success and fills
// module_base with the remote HMODULE (0 on failure).
bool InjectDll(uint32_t pid, const std::string& dll_path, uintptr_t* module_base = nullptr, std::string* error = nullptr);

}  // namespace troy::loader
