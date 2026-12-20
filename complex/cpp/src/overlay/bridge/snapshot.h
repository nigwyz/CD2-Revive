#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace troy::bridge {

// One enemy/teammate as projected by the in-game agent. All coordinates are normalized to the
// 1334x750 design space (0..1, origin top-left) so the overlay is independent of DPI/backbuffer size.
struct EntityView {
    int id = 0;
    bool team = false;
    bool visible = true;
    bool downed = false;

    int hp = 0;
    int max_hp = 0;
    float dist_m = 0.0f;
    std::string name;
    std::string weapon;

    bool has_box = false;
    float box[4] = {0.0f, 0.0f, 0.0f, 0.0f};  // u0, v0, u1, v1 (top-left origin)
    bool has_edge = false;
    float edge[2] = {0.0f, 0.0f};             // normalized anchor for off-screen marker

    bool has_radar = false;
    float radar[2] = {0.0f, 0.0f};            // radar-plane offset in [-1..1], +y = up on the radar disc
    bool has_facing = false;
    float facing[2] = {0.0f, 0.0f};           // unit facing vector in radar plane
    float height_delta = 0.0f;                // world y delta vs local player (units) for chevrons
};

// World item marker (chest / airdrop / vehicle / dead box).
struct ItemView {
    std::string kind;   // chest | airdrop | vehicle | deadbox
    std::string label;
    float dist_m = 0.0f;
    float x = 0.0f;     // normalized
    float y = 0.0f;
    int rarity = 4;
};

struct HitView {
    double ts = 0.0;
    int id = 0;
    int delta = 0;
    int hp = 0;
    int max_hp = 0;
    std::string text;
};

// Latest game frame pushed by the agent.
struct Snapshot {
    bool valid = false;
    double ts = 0.0;
    unsigned long long seq = 0;

    int game_state = 0;
    int hp = 0;
    int max_hp = 0;
    bool firing = false;
    bool suppressed = false;

    std::string weapon_name;
    int gun_type = -1;
    int item_id = 0;

    bool aim_active = false;
    int aim_target = 0;
    unsigned long long aim_ticks = 0;
    float aim_dyaw_deg = 0.0f;
    float aim_dpitch_deg = 0.0f;
    float aim_lead_s = 0.0f;

    float cam_yaw = 0.0f;
    float cam_pitch = 0.0f;

    int count_enemy = 0;
    int count_visible = 0;
    int count_team = 0;
    int count_xray = 0;

    std::vector<EntityView> entities;
    std::vector<ItemView> items;
    std::vector<HitView> hits;
};

// Parses one newline-delimited JSON frame from the agent. Returns false on invalid input.
bool ParseFrame(const std::string& line, Snapshot& out, std::string* error = nullptr);

}  // namespace troy::bridge
