#pragma once

#include <cstdint>
#include <string>

namespace troy::loader {

// Client for the CDRevive dev console (autorun/00_console.py):
// send Python source -> shutdown(SD_SEND) -> read stdout/traceback until EOF.
class ConsoleClient {
  public:
    ConsoleClient() = default;
    ~ConsoleClient() { Close(); }

    bool Connect(uint16_t port, int timeout_ms);
    void Close();
    bool Connected() const;

    std::string Exec(const std::string& py_source, int timeout_ms = 8000);

  private:
    uintptr_t sock_ = ~uintptr_t(0);
};

// Polls the console with a `print 'PONG'` probe until it answers (game finished booting).
bool WaitForConsole(uint16_t port, int timeout_seconds, ConsoleClient& out);

}  // namespace troy::loader
