// Core unit tests (no game client, no D3D device needed).
#include "common/protocol.h"
#include "dumper/dumper.h"
#include "dumper/schema_registry.h"
#include "nlohmann/json.hpp"
#include "overlay/bridge/bridge_server.h"
#include "overlay/bridge/command.h"
#include "overlay/bridge/snapshot.h"
#include "overlay/config/defaults.h"
#include "overlay/config/settings.h"
#include "overlay/config/settings_io.h"
#include "overlay/config/settings_schema.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

using namespace troy;

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(name, cond)                                                        \
    do {                                                                         \
        if (cond) {                                                              \
            ++g_passed;                                                          \
        } else {                                                                 \
            ++g_failed;                                                          \
            std::printf("FAIL: %s  (%s:%d)\n", name, __FILE__, __LINE__);        \
        }                                                                        \
    } while (0)

static std::string ReadFile(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static std::string TempDumpDir() {
    char buf[MAX_PATH] = {};
    GetTempPathA(MAX_PATH, buf);
    std::string dir = std::string(buf) + "troy-plus-test-dumps";
    CreateDirectoryA(dir.c_str(), nullptr);
    return dir;
}

static void TestSettings() {
    config::Store s;
    config::RegisterDefaults(s);
    CHECK("defaults.count", s.All().size() == 110);
    CHECK("defaults.aimbot", s.GetBool("aimbot", false) == true);
    CHECK("defaults.menu_key", s.GetInt("menu_key", 0) == 74);
    CHECK("defaults.aim_mode", s.GetString("aim_mode") == "hold");
    CHECK("defaults.bone_map", s.GetString("aim_bone_map", "").find("4:head") != std::string::npos);

    const std::string example = ReadFile(std::string(TROY_TEST_DATA_DIR) + "/settings.example.json");
    CHECK("example.nonempty", example.size() > 500);
    config::Store s2;
    config::RegisterDefaults(s2);
    CHECK("example.parse", s2.FromJsonString(example));
    CHECK("example.values_match_defaults", s2.GetString("aim_bone") == s.GetString("aim_bone") &&
                                               s2.GetFloat("aim_fov_px") == s.GetFloat("aim_fov_px"));
    CHECK("example.roundtrip", s2.ToJsonString().size() > 500);

    const float old_fov = s2.GetFloat("aim_fov_px", 0.0f);
    CHECK("set.float", s2.SetFloat("aim_fov_px", old_fov + 15.0f));
    CHECK("dirty.flag", s2.Dirty());
    s2.ClearDirty();
    CHECK("cleardirty", !s2.Dirty());
    CHECK("reset_key", s2.ResetKeyToDefault("aim_fov_px") && s2.GetFloat("aim_fov_px", 0.0f) == old_fov);
    CHECK("reset_all", (s2.ResetToDefaults(), s2.GetFloat("aim_fov_px", 0.0f) == old_fov));

    for (const auto& row : config::AllRows()) {
        const std::string key = row.key;
        if (row.type == config::RowType::Action) {
            CHECK("schema.action_prefix", key.size() > 5 && key.compare(0, 5, "_act_") == 0);
        } else {
            if (!s.Has(key)) std::printf("FAIL: schema key missing in defaults: %s\n", key.c_str());
            CHECK("schema.key_exists", s.Has(key));
        }
    }
    CHECK("schema.tab_names", std::string(config::TabName(config::Tab::Misc)) == "MISC");
    CHECK("schema.rows_aimbot", config::ForTab(config::Tab::Aimbot).size() == 22);
    CHECK("schema.rows_misc", config::ForTab(config::Tab::Misc).size() == 17);
}

static void TestSnapshotParse() {
    const std::string line = R"({"t":"frame","seq":42,"ts":1700.5,"gs":1,"hp":100,"mhp":100,"hidden":false,"yaw":-85.2,"pitch":0.8,
        "weapon":{"gt":4,"iid":1423,"name":"VHS"},
        "aim":{"active":true,"target":9001,"ticks":321,"dyaw":0.03,"dpitch":-0.01,"lead":0.0},
        "counts":{"enemy":2,"vis":1,"team":1,"xray":0},
        "entities":[
          {"id":9001,"team":false,"vis":true,"downed":false,"hp":80,"mhp":100,"d":60.2,"hdy":4.5,"name":"ENEMY  60m  HP 80/100",
           "bmin":[0.40,0.30],"bmax":[0.46,0.70],"radar":[0.1,-0.4],"facing":[0.7,0.7]},
          {"id":9003,"team":true,"vis":false,"downed":true,"hp":0,"mhp":100,"d":70.0,"name":"TEAM  70m","edge":[0.98,0.5],"radar":[-0.5,0.2]}
        ],
        "items":[{"kind":"chest","label":"CHEST  54m","d":54.0,"x":0.37,"y":0.55,"rarity":4}],
        "hits":[{"ts":1700.1,"id":9001,"delta":-20,"hp":80,"mhp":100,"text":"HIT #9001  -20  HP 80/100"}]})";
    bridge::Snapshot s;
    std::string err;
    CHECK("snapshot.parse", bridge::ParseFrame(line, s, &err));
    CHECK("snapshot.seq", s.seq == 42);
    CHECK("snapshot.weapon", s.weapon_name == "VHS" && s.gun_type == 4 && s.item_id == 1423);
    CHECK("snapshot.aim", s.aim_active && s.aim_target == 9001 && s.aim_ticks == 321);
    CHECK("snapshot.counts", s.count_enemy == 2 && s.count_visible == 1 && s.count_team == 1);
    CHECK("snapshot.entities", s.entities.size() == 2);
    if (s.entities.size() == 2) {
        const auto& e = s.entities[0];
        const auto approx = [](float a, float b) { return a > b - 1e-4f && a < b + 1e-4f; };
        std::printf("dbg entity0 id=%d box=%d [%g %g %g %g] radar=%d [%g %g] facing=%d [%g %g]\n", e.id,
                    e.has_box ? 1 : 0, e.box[0], e.box[1], e.box[2], e.box[3], e.has_radar ? 1 : 0, e.radar[0],
                    e.radar[1], e.has_facing ? 1 : 0, e.facing[0], e.facing[1]);
        CHECK("snapshot.box", e.has_box && approx(e.box[0], 0.40f) && approx(e.box[3], 0.70f));
        CHECK("snapshot.radar", e.has_radar && approx(e.radar[0], 0.1f) && approx(e.radar[1], -0.4f));
        CHECK("snapshot.facing", e.has_facing && approx(e.facing[0], 0.7f));
        CHECK("snapshot.team_edge", s.entities[1].team && s.entities[1].has_edge && s.entities[1].downed);
    }
    CHECK("snapshot.items", s.items.size() == 1 && s.items[0].kind == "chest" && s.items[0].rarity == 4);
    CHECK("snapshot.hits", s.hits.size() == 1 && s.hits[0].delta == -20);

    bridge::Snapshot bad;
    CHECK("snapshot.reject_bad", !bridge::ParseFrame("not json", bad, &err));
    CHECK("snapshot.reject_other", !bridge::ParseFrame("{\"t\":\"settings\",\"values\":{}}", bad, &err));
}

static void TestCommands() {
    config::Store s;
    config::RegisterDefaults(s);
    const auto j = nlohmann::json::parse(bridge::BuildSettingsCommand(s));
    CHECK("cmd.settings.type", j.value("t", std::string()) == "settings");
    CHECK("cmd.settings.values", j["values"].is_object() && j["values"]["aimbot"].is_boolean());
    const auto in = nlohmann::json::parse(bridge::BuildInputCommand(true, false));
    CHECK("cmd.input", in["t"] == "input" && in["aim_down"] == true && in["panic"] == false);
    const auto tp = nlohmann::json::parse(bridge::BuildTeleportCommand(15.0f));
    CHECK("cmd.teleport", tp["t"] == "action" && tp["name"] == "teleport" && tp["dist"] == 15.0);
    const auto dp = nlohmann::json::parse(bridge::BuildDumpCommand("weapons"));
    CHECK("cmd.dump", dp["t"] == "action" && dp["name"] == "dump" && dp["kind"] == "weapons");
}

static void TestDumper() {
    dumper::SchemaRegistry::Instance().Clear();
    dumper::Dumper d;
    d.SetOutputDir(TempDumpDir());
    const std::string weapons = R"({"t":"dump","kind":"weapons","data":{"count":2,"guns":[{"id":1423,"gun_name":"vhs","gun_type":4,"instant_hit":1,"bullet_speed":0,"max_damage":20.5}]}})";
    CHECK("dumper.weapons.handle", d.HandleMessage(weapons));
    CHECK("dumper.weapons.registry", !dumper::SchemaRegistry::Instance().WeaponColumns().empty());
    CHECK("dumper.weapons.file", d.LastFile("weapons").find("weapons.json") != std::string::npos);
    const std::string sockets = R"({"t":"dump","kind":"sockets","data":{"sockets":{"head":{"ok":true,"offset_y":17.7},"neck":{"ok":false,"offset_y":0.0}}}})";
    CHECK("dumper.sockets.handle", d.HandleMessage(sockets));
    CHECK("dumper.sockets.registry", dumper::SchemaRegistry::Instance().Sockets().size() == 2);
    const std::string entities = R"({"t":"dump","kind":"entities","data":{"classes":{"Avatar":{"id":"int","position":"vec3"},"Chest":{"position":"vec3"}}}})";
    CHECK("dumper.entities.handle", d.HandleMessage(entities));
    CHECK("dumper.entities.registry", dumper::SchemaRegistry::Instance().Fields("Avatar").size() == 2);
    const std::string camera = R"({"t":"dump","kind":"camera","data":{"ok":true,"fov":54.0,"design":[1334.0,750.0],"yaw_deg":-85.2}})";
    CHECK("dumper.camera.handle", d.HandleMessage(camera));
    CHECK("dumper.camera.registry", dumper::SchemaRegistry::Instance().Fields("Camera").size() == 4);
    CHECK("dumper.ignore_frame", !d.HandleMessage("{\"t\":\"frame\"}"));
    const std::string schema = dumper::SchemaRegistry::Instance().ToJson();
    CHECK("dumper.schema.json", schema.find("\"sockets\"") != std::string::npos && schema.find("gun_name:int") != std::string::npos ||
                                    schema.find("gun_name:str") != std::string::npos);
}

static void TestBridgeRoundtrip() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    bridge::BridgeServer srv;
    const uint16_t port = 47791;
    CHECK("bridge.start", srv.Start(port));
    if (!srv.Connected()) {
        // wait for listener thread
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    SOCKET cli = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bool connected = false;
    for (int i = 0; i < 40 && !connected; ++i) {
        if (connect(cli, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) {
            connected = true;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    CHECK("bridge.client_connect", connected);
    if (connected) {
        const std::string frame = "{\"t\":\"frame\",\"seq\":1,\"ts\":1.0,\"gs\":1,\"hp\":100,\"mhp\":100,\"entities\":[{\"id\":7,\"team\":false,\"vis\":true,\"hp\":50,\"mhp\":100,\"d\":12.5,\"bmin\":[0.1,0.2],\"bmax\":[0.2,0.4]}],\"counts\":{\"enemy\":1}}\n";
        send(cli, frame.data(), static_cast<int>(frame.size()), 0);
        bridge::Snapshot snap;
        bool got = false;
        for (int i = 0; i < 60 && !got; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            got = srv.GetSnapshot(snap);
        }
        CHECK("bridge.received_frame", got && snap.entities.size() == 1 && snap.entities[0].id == 7);
        CHECK("bridge.frames_counter", srv.FramesReceived() >= 1);
        CHECK("bridge.send_line", srv.SendLine("{\"t\":\"input\",\"aim_down\":true,\"panic\":false}"));
        char buf[512];
        int n = 0;
        for (int i = 0; i < 20 && n <= 0; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            n = recv(cli, buf, sizeof(buf) - 1, 0);
        }
        if (n > 0) buf[n] = 0;
        CHECK("bridge.client_got_cmd", n > 0 && std::string(buf).find("aim_down") != std::string::npos);
    }
    closesocket(cli);
    srv.Stop();
    WSACleanup();
}

int main() {
    std::printf("troy_tests\n");
    TestSettings();
    TestSnapshotParse();
    TestCommands();
    TestDumper();
    TestBridgeRoundtrip();
    std::printf("---\npassed: %d  failed: %d\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
