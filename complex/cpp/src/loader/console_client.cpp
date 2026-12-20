#include "loader/console_client.h"

#include "common/log.h"
#include "common/protocol.h"

#include <chrono>
#include <cstring>
#include <thread>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

namespace troy::loader {
namespace {
constexpr uintptr_t kInvalid = static_cast<uintptr_t>(INVALID_SOCKET);
void EnsureWsa() {
    static bool done = false;
    if (!done) {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        done = true;
    }
}
}  // namespace

bool ConsoleClient::Connect(uint16_t port, int timeout_ms) {
    EnsureWsa();
    Close();
    const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);
    const int rc = connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    if (rc != 0 && WSAGetLastError() != WSAEWOULDBLOCK) {
        closesocket(s);
        return false;
    }
    if (rc != 0) {
        fd_set wfds, efds;
        FD_ZERO(&wfds);
        FD_ZERO(&efds);
        FD_SET(s, &wfds);
        FD_SET(s, &efds);
        timeval tv;
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        const int sel = select(0, nullptr, &wfds, &efds, &tv);
        if (sel <= 0 || FD_ISSET(s, &efds)) {
            closesocket(s);
            return false;
        }
        int soerr = 0;
        int len = sizeof(soerr);
        getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&soerr), &len);
        if (soerr != 0) {
            closesocket(s);
            return false;
        }
    }
    nb = 0;
    ioctlsocket(s, FIONBIO, &nb);
    DWORD rto = timeout_ms > 0 ? static_cast<DWORD>(timeout_ms) : 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&rto), sizeof(rto));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&rto), sizeof(rto));
    sock_ = static_cast<uintptr_t>(s);
    return true;
}

void ConsoleClient::Close() {
    if (sock_ != kInvalid) {
        closesocket(static_cast<SOCKET>(sock_));
        sock_ = kInvalid;
    }
}

bool ConsoleClient::Connected() const { return sock_ != kInvalid; }

std::string ConsoleClient::Exec(const std::string& py_source, int timeout_ms) {
    if (sock_ == kInvalid) return "";
    const SOCKET s = static_cast<SOCKET>(sock_);
    DWORD rto = static_cast<DWORD>(timeout_ms);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&rto), sizeof(rto));

    size_t sent = 0;
    while (sent < py_source.size()) {
        const int n = send(s, py_source.data() + sent, static_cast<int>(py_source.size() - sent), 0);
        if (n <= 0) {
            Close();
            return "";
        }
        sent += static_cast<size_t>(n);
    }
    shutdown(s, SD_SEND);

    std::string out;
    char buf[4096];
    for (;;) {
        const int n = recv(s, buf, sizeof(buf), 0);
        if (n > 0) {
            out.append(buf, static_cast<size_t>(n));
            continue;
        }
        break;
    }
    Close();
    return out;
}

bool WaitForConsole(uint16_t port, int timeout_seconds, ConsoleClient& out) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_seconds);
    int attempt = 0;
    while (std::chrono::steady_clock::now() < deadline) {
        ++attempt;
        if (out.Connect(port, 1200)) {
            const std::string reply = out.Exec("print 'PONG'", 2500);
            if (reply.find("PONG") != std::string::npos) {
                TROY_LOG_INFO("console", "dev console ready after %d probes", attempt);
                return true;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1200));
    }
    return false;
}

}  // namespace troy::loader
