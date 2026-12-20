#pragma once

#include "overlay/bridge/snapshot.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

namespace troy::bridge {

// TCP server on 127.0.0.1:47778. The in-game Python agent connects as a client and streams
// newline-delimited JSON frames; the overlay pushes settings/input/action commands back.
class BridgeServer {
  public:
    BridgeServer() = default;
    ~BridgeServer();

    bool Start(uint16_t port = 47778);
    void Stop();

    bool Connected() const { return connected_.load(); }
    double LastFrameTime() const;
    uint64_t FramesReceived() const { return frames_received_.load(); }
    uint64_t ParseErrors() const { return parse_errors_.load(); }

    // Copies the latest parsed snapshot (thread-safe).
    bool GetSnapshot(Snapshot& out) const;

    // Sends one JSON line to the agent (no-op when not connected). Thread-safe.
    bool SendLine(const std::string& json_line);

    // Optional sink for non-frame messages (dumps) - invoked from the network thread.
    using MessageHandler = void (*)(const std::string& line);
    void SetMessageHandler(MessageHandler handler) { msg_handler_ = handler; }

  private:
    void ThreadMain();
    void HandleLine(const std::string& line);

    uint16_t port_ = 47778;
    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};
    double last_frame_ts_ = 0.0;   // guarded by snapshot_mutex_
    std::atomic<uint64_t> frames_received_{0};
    std::atomic<uint64_t> parse_errors_{0};

    std::thread thread_;
    mutable std::mutex snapshot_mutex_;
    Snapshot snapshot_;

    std::mutex send_mutex_;
    uintptr_t client_socket_ = ~uintptr_t(0);
    uintptr_t listen_socket_ = ~uintptr_t(0);
    MessageHandler msg_handler_ = nullptr;
};

}  // namespace troy::bridge
