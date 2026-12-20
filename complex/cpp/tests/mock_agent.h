#pragma once

#include <cstdint>

namespace troy::selftest {

// Streams synthetic frames to the overlay bridge (127.0.0.1:port) from a background thread.
void StartMockAgent(uint16_t port, float fps = 60.0f);
void StopMockAgent();
uint64_t MockFramesSent();

}  // namespace troy::selftest
