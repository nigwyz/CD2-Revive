#include "common/log.h"

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace troy::log {
namespace {

std::mutex g_mutex;
FILE* g_file = nullptr;
Level g_min = Level::Info;

const char* LevelName(Level l) {
    switch (l) {
        case Level::Debug: return "DBG";
        case Level::Info:  return "INF";
        case Level::Warn:  return "WRN";
        case Level::Error: return "ERR";
    }
    return "???";
}

}  // namespace

void Init(const std::string& path, Level min_level) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_min = min_level;
    if (g_file) {
        std::fclose(g_file);
        g_file = nullptr;
    }
    if (!path.empty()) {
        g_file = std::fopen(path.c_str(), "a");
    }
}

void Close() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_file) {
        std::fclose(g_file);
        g_file = nullptr;
    }
}

void SetMinLevel(Level lvl) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_min = lvl;
}

void Write(Level lvl, const char* tag, const char* fmt, ...) {
    if (static_cast<int>(lvl) < static_cast<int>(g_min)) return;

    char msg[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    SYSTEMTIME st;
    GetLocalTime(&st);
    char line[2304];
    std::snprintf(line, sizeof(line), "[%02d:%02d:%02d.%03d] [%s] [%s] %s\n",
                  st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                  LevelName(lvl), tag ? tag : "-", msg);

    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_file) {
        std::fputs(line, g_file);
        std::fflush(g_file);
    }
    OutputDebugStringA(line);
}

}  // namespace troy::log
