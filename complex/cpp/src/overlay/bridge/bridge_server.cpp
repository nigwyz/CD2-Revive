#include "overlay/bridge/bridge_server.h"

#include "common/log.h"
#include "common/protocol.h"
#include "nlohmann/json.hpp"

#include <chrono>
#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

namespace troy::bridge {
namespace {

double NowTs() {
    using namespace std::chrono;
    return duration_cast<duration<double>>(system_clock::now().time_since_epoch()).count();
}

constexpr uintptr_t kInvalidSocket = static_cast<uintptr_t>(INVALID_SOCKET);

void CloseSocket(uintptr_t& s) {
    if (s != kInvalidSocket) {
        closesocket(static_cast<SOCKET>(s));
        s = kInvalidSocket;
    }
}

}  // namespace

BridgeServer::~BridgeServer() { Stop(); }

bool BridgeServer::Start(uint16_t port) {
    if (running_.load()) return true;
    port_ = port;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        TROY_LOG_ERR("bridge", "WSAStartup failed");
        return false;
    }

    const SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (srv == INVALID_SOCKET) {
        TROY_LOG_ERR("bridge", "socket() failed: %d", WSAGetLastError());
        return false;
    }
    BOOL yes = TRUE;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        TROY_LOG_ERR("bridge", "bind(%u) failed: %d", port, WSAGetLastError());
        closesocket(srv);
        return false;
    }
    if (listen(srv, 1) != 0) {
        TROY_LOG_ERR("bridge", "listen failed: %d", WSAGetLastError());
        closesocket(srv);
        return false;
    }
    u_long nb = 1;
    ioctlsocket(srv, FIONBIO, &nb);

    listen_socket_ = static_cast<uintptr_t>(srv);
    running_.store(true);
    thread_ = std::thread(&BridgeServer::ThreadMain, this);
    TROY_LOG_INFO("bridge", "listening on 127.0.0.1:%u", port);
    return true;
}

void BridgeServer::Stop() {
    if (!running_.load()) return;
    running_.store(false);
    if (thread_.joinable()) thread_.join();
    std::lock_guard<std::mutex> lock(send_mutex_);
    CloseSocket(client_socket_);
    CloseSocket(listen_socket_);
    connected_.store(false);
    WSACleanup();
}

void BridgeServer::ThreadMain() {
    std::string buffer;
    char chunk[8192];
    while (running_.load()) {
        const SOCKET ls = static_cast<SOCKET>(listen_socket_);
        if (client_socket_ == kInvalidSocket) {
            sockaddr_in cli;
            int clen = sizeof(cli);
            const SOCKET c = accept(ls, reinterpret_cast<sockaddr*>(&cli), &clen);
            if (c != INVALID_SOCKET) {
                u_long nb = 1;
                ioctlsocket(c, FIONBIO, &nb);
                BOOL nodelay = TRUE;
                setsockopt(c, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&nodelay), sizeof(nodelay));
                std::lock_guard<std::mutex> lock(send_mutex_);
                client_socket_ = static_cast<uintptr_t>(c);
                connected_.store(true);
                buffer.clear();
                TROY_LOG_INFO("bridge", "agent connected");
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(15));
                continue;
            }
        }

        const SOCKET cs = static_cast<SOCKET>(client_socket_);
        if (cs == kInvalidSocket || cs == static_cast<SOCKET>(INVALID_SOCKET)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        const int n = recv(cs, chunk, sizeof(chunk), 0);
        if (n > 0) {
            buffer.append(chunk, static_cast<size_t>(n));
            size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                std::string line = buffer.substr(0, pos);
                buffer.erase(0, pos + 1);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (!line.empty()) HandleLine(line);
            }
            if (buffer.size() > (1u << 20)) buffer.clear();  // runaway line
        } else if (n == 0) {
            TROY_LOG_INFO("bridge", "agent disconnected");
            std::lock_guard<std::mutex> lock(send_mutex_);
            CloseSocket(client_socket_);
            connected_.store(false);
        } else {
            const int err = WSAGetLastError();
            if (err != WSAEWOULDBLOCK) {
                TROY_LOG_WARN("bridge", "recv error %d - dropping agent", err);
                std::lock_guard<std::mutex> lock(send_mutex_);
                CloseSocket(client_socket_);
                connected_.store(false);
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
            }
        }
    }
}

void BridgeServer::HandleLine(const std::string& line) {
    // Peek at the type: "frame" goes to the snapshot parser, everything else to the optional sink.
    bool is_frame = line.find("\"t\":\"frame\"") != std::string::npos ||
                    line.find("\"t\": \"frame\"") != std::string::npos;
    if (is_frame) {
        Snapshot s;
        std::string err;
        if (ParseFrame(line, s, &err)) {
            {
                std::lock_guard<std::mutex> lock(snapshot_mutex_);
                snapshot_ = std::move(s);
                last_frame_ts_ = NowTs();
            }
            frames_received_.fetch_add(1);
        } else {
            parse_errors_.fetch_add(1);
            if (parse_errors_.load() <= 5) {
                TROY_LOG_WARN("bridge", "frame parse error: %s", err.c_str());
            }
        }
        return;
    }
    if (msg_handler_) msg_handler_(line);
}

double BridgeServer::LastFrameTime() const {
    std::lock_guard<std::mutex> lock(snapshot_mutex_);
    return last_frame_ts_;
}

bool BridgeServer::GetSnapshot(Snapshot& out) const {
    std::lock_guard<std::mutex> lock(snapshot_mutex_);
    if (!snapshot_.valid) return false;
    out = snapshot_;
    return true;
}

bool BridgeServer::SendLine(const std::string& json_line) {
    std::lock_guard<std::mutex> lock(send_mutex_);
    if (client_socket_ == kInvalidSocket) return false;
    const SOCKET cs = static_cast<SOCKET>(client_socket_);
    std::string data = json_line;
    data.push_back('\n');
    size_t sent = 0;
    while (sent < data.size()) {
        const int n = send(cs, data.data() + sent, static_cast<int>(data.size() - sent), 0);
        if (n == SOCKET_ERROR) {
            const int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }
            CloseSocket(client_socket_);
            connected_.store(false);
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

}  // namespace troy::bridge
