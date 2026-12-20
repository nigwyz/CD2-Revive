#pragma once

#include <string>

namespace troy::log {

enum class Level { Debug = 0, Info = 1, Warn = 2, Error = 3 };

// Opens the log file (appends). Empty path disables file output.
void Init(const std::string& path, Level min_level = Level::Info);
void Close();
void SetMinLevel(Level lvl);

void Write(Level lvl, const char* tag, const char* fmt, ...);

}  // namespace troy::log

#define TROY_LOG_INFO(tag, ...) ::troy::log::Write(::troy::log::Level::Info, tag, __VA_ARGS__)
#define TROY_LOG_WARN(tag, ...) ::troy::log::Write(::troy::log::Level::Warn, tag, __VA_ARGS__)
#define TROY_LOG_ERR(tag, ...)  ::troy::log::Write(::troy::log::Level::Error, tag, __VA_ARGS__)
