#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace troy::overlay {

// Entry points used by the overlay DLL (dllmain.cpp) and by the selftest executable.
void Start(HMODULE self);
void Stop();

}  // namespace troy::overlay
