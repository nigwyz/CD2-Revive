// Synthetic agent used by troy-selftest.exe (no game required): streams JSON frames over the
// same loopback protocol the Python agent uses, with moving targets, items and hit events.
#include "mock_agent.h"

#include "overlay/bridge/command.h"
#include "overlay/bridge/snapshot.h"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

namespace troy::selftest {
namespace {

std::atomic<bool> g_running{false};
std::atomic<uint64_t> g_sent{0};
std::thread g_thread;

double NowEpoch() {
    using namespace std::chrono;
    return duration_cast<duration<double>>(system_clock::now().time_since_epoch()).count();
}

nlohmann::json MakeFrame(uint64_t seq, double t) {
    nlohmann::json ents = nlohmann::json::array();
    struct Spec {
        int id;
        bool team;
        bool vis;
        int hp;
        double dist;
        double u;        // horizontal centre (normalized 0..1)
        double feet_y;   // feet line on screen (normalized 0..1, top-left origin)
    };
    // box heights follow the real projection formula: h = 18 * fpx / (d*10), fpx = (750/2)/tan(27deg)
    const double fpx = 375.0 / std::tan(27.0 * 3.14159265358979 / 180.0);
    const Spec specs[] = {
        {9001, false, true, 100, 18.0, 0.44 + 0.05 * std::sin(t * 0.9), 0.62},
        {9002, false, true, 62, 47.0, 0.60 + 0.04 * std::cos(t * 0.6), 0.60},
        {9003, false, false, 30, 68.0, 0.68 + 0.03 * std::sin(t * 0.5 + 1.0), 0.58},
        {9004, true, true, 88, 22.0, 0.33 + 0.03 * std::cos(t * 0.7), 0.60},
        {9005, false, true, 100, 130.0, 0.82, 0.58},
        {9006, false, true, 100, 92.0, 0.995, 0.58},
    };
    for (const auto& s : specs) {
        nlohmann::json e;
        e["id"] = s.id;
        e["team"] = s.team;
        e["vis"] = s.vis;
        e["downed"] = false;
        e["hp"] = s.hp;
        e["mhp"] = 100;
        e["d"] = s.dist;
        e["hdy"] = 5.0;
        char label[96];
        std::snprintf(label, sizeof(label), "%s  %dm  HP %d/100", s.team ? "TEAM" : "ENEMY", static_cast<int>(s.dist), s.hp);
        e["name"] = label;
        if (s.id == 9006) {
            e["edge"] = nlohmann::json::array({0.985, 0.5});
        } else {
            const double h = (18.0 * fpx / (s.dist * 10.0)) / 750.0;
            const double w = std::max(0.012, h * 0.55);
            e["bmin"] = nlohmann::json::array({s.u - w * 0.5, s.feet_y - h});
            e["bmax"] = nlohmann::json::array({s.u + w * 0.5, s.feet_y});
        }
        const double ang = t * 1.3 + s.id * 0.3;
        e["radar"] = nlohmann::json::array({0.55 * std::cos(ang), 0.55 * std::sin(ang)});
        e["facing"] = nlohmann::json::array({std::cos(ang + 1.5), std::sin(ang + 1.5)});
        ents.push_back(e);
    }
    nlohmann::json items = nlohmann::json::array();
    items.push_back({{"kind", "chest"}, {"label", "CHEST  54m"}, {"d", 54.0}, {"x", 0.37}, {"y", 0.55}, {"rarity", 4}});
    items.push_back({{"kind", "airdrop"}, {"label", "AIRDROP  96m"}, {"d", 96.0}, {"x", 0.70}, {"y", 0.36}, {"rarity", 5}});
    nlohmann::json hits = nlohmann::json::array();
    hits.push_back({{"ts", t - 0.4}, {"id", 9002}, {"delta", -38}, {"hp", 62}, {"mhp", 100},
                    {"text", "HIT #9002  -38  HP 62/100"}});

    nlohmann::json f;
    f["t"] = "frame";
    f["seq"] = seq;
    f["ts"] = t;
    f["gs"] = 1;
    f["hp"] = 100;
    f["mhp"] = 100;
    f["hidden"] = false;
    f["yaw"] = -85.0;
    f["pitch"] = 0.8;
    f["weapon"] = {{"gt", 4}, {"iid", 1423}, {"name", "VHS"}};
    f["aim"] = {{"active", true}, {"target", 9001}, {"ticks", seq}, {"dyaw", 0.03}, {"dpitch", 0.01}, {"lead", 0.0}};
    f["counts"] = {{"enemy", 5}, {"vis", 4}, {"team", 1}, {"xray", 0}};
    f["entities"] = ents;
    f["items"] = items;
    f["hits"] = hits;
    return f;
}

void ThreadMain(uint16_t port, float fps) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = INVALID_SOCKET;
    const auto start = std::chrono::steady_clock::now();
    uint64_t seq = 0;
    while (g_running.load()) {
        if (sock == INVALID_SOCKET) {
            sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            sockaddr_in addr;
            std::memset(&addr, 0, sizeof(addr));
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
                closesocket(sock);
                sock = INVALID_SOCKET;
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                continue;
            }
            int nodelay = 1;
            setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&nodelay), sizeof(nodelay));
            u_long nb = 1;
            ioctlsocket(sock, FIONBIO, &nb);   // non-blocking command drain
            seq = 0;
        }
        const double t = NowEpoch();
        std::string line = MakeFrame(seq, t).dump();
        line.push_back('\n');
        const int n = send(sock, line.data(), static_cast<int>(line.size()), 0);
        if (n <= 0) {
            closesocket(sock);
            sock = INVALID_SOCKET;
            continue;
        }
        ++seq;
        g_sent.fetch_add(1);
        // drain commands from the overlay (keeps the socket clean)
        char buf[4096];
        recv(sock, buf, sizeof(buf), 0);

        const double target_dt = 1.0 / static_cast<double>(fps);
        const auto next = start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                      std::chrono::duration<double>(static_cast<double>(seq) * target_dt));
        std::this_thread::sleep_until(next);
    }
    if (sock != INVALID_SOCKET) closesocket(sock);
    WSACleanup();
}

}  // namespace

void StartMockAgent(uint16_t port, float fps) {
    if (g_running.load()) return;
    g_running.store(true);
    g_sent.store(0);
    g_thread = std::thread(&ThreadMain, port, fps);
}

void StopMockAgent() {
    if (!g_running.load()) return;
    g_running.store(false);
    if (g_thread.joinable()) g_thread.join();
}

uint64_t MockFramesSent() { return g_sent.load(); }

}  // namespace troy::selftest
