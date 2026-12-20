#include "overlay/config/settings_schema.h"

#include <map>

namespace troy::config {
namespace {

using T = Tab;
using R = RowType;

std::vector<SchemaRow> BuildRows() {
    std::vector<SchemaRow> r;

    // ---------------- AIMBOT ----------------
    r.push_back({T::Aimbot, "Aimbot", "aimbot", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Mode", "aim_mode", R::Enum, {"hold", "toggle"}, 0, 0, 0});
    r.push_back({T::Aimbot, "Bone", "aim_bone", R::Enum, {"auto", "head", "neck", "chest"}, 0, 0, 0});
    r.push_back({T::Aimbot, "FOV px", "aim_fov_px", R::Float, {}, 20.0f, 400.0f, 5.0f});
    r.push_back({T::Aimbot, "FOV circle", "show_fov_circle", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Smooth", "aim_smooth", R::Float, {}, 1.0f, 20.0f, 0.5f});
    r.push_back({T::Aimbot, "Snap deg", "aim_snap_deg", R::Float, {}, 0.0f, 6.0f, 0.1f});
    r.push_back({T::Aimbot, "Fast deg", "aim_fast_deg", R::Float, {}, 0.0f, 15.0f, 0.5f});
    r.push_back({T::Aimbot, "Deadzone deg", "aim_deadzone_deg", R::Float, {}, 0.0f, 2.0f, 0.02f});
    r.push_back({T::Aimbot, "Reaction ms", "aim_reaction_ms", R::Float, {}, 0.0f, 500.0f, 10.0f});
    r.push_back({T::Aimbot, "Aim distance m", "aim_dist", R::Float, {}, 10.0f, 500.0f, 10.0f});
    r.push_back({T::Aimbot, "Visible only", "aim_visible_only", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Aim at downed", "aim_at_downed", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Aim at friends", "aim_at_friends", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Single lock", "aim_single_lock", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Prediction s", "aim_prediction", R::Float, {}, -1.0f, 0.5f, 0.01f});
    r.push_back({T::Aimbot, "RCS deg/tick", "aim_rcs", R::Float, {}, 0.0f, 2.0f, 0.05f});
    r.push_back({T::Aimbot, "ADS zoom", "aim_ads", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "No recoil", "no_recoil", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "No spread", "no_spread", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "Rapid fire", "rapid_fire", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Aimbot, "No reload", "no_reload", R::Bool, {}, 0, 0, 0});

    // ---------------- VISUALS ----------------
    r.push_back({T::Visuals, "Show enemies", "show_enemy", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Box", "show_box", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Box fill", "box_fill", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Skeleton", "show_skeleton", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Snap line", "show_line", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Distance", "show_distance", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "HP bar", "show_hp", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Name", "show_name", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Platform", "show_platform", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Enemy weapon", "show_enemy_weapon", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Show teammates", "show_team", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Edge markers", "show_edge", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "X-ray outline", "xray_outline", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Visibility check", "visibility_check", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Far marker h", "far_marker_h", R::Float, {}, 0.0f, 40.0f, 2.0f});
    r.push_back({T::Visuals, "Max dist m", "max_enemy_dist", R::Float, {}, 50.0f, 1000.0f, 25.0f});
    r.push_back({T::Visuals, "Chests", "show_chest", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Airdrops", "show_airdrop", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Vehicles", "show_vehicle", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Dead boxes", "show_deadbox", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Visuals, "Hit log", "hit_log", R::Bool, {}, 0, 0, 0});

    // ---------------- RADAR ----------------
    r.push_back({T::Radar, "Radar", "radar", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Radar, "Size", "radar_size", R::Float, {}, 30.0f, 140.0f, 4.0f});
    r.push_back({T::Radar, "X", "radar_x", R::Float, {}, 30.0f, 1300.0f, 8.0f});
    r.push_back({T::Radar, "Y", "radar_y", R::Float, {}, 30.0f, 720.0f, 8.0f});
    r.push_back({T::Radar, "Range m", "radar_range_m", R::Float, {}, 20.0f, 400.0f, 10.0f});
    r.push_back({T::Radar, "Border", "radar_border", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Radar, "Draw team", "radar_draw_team", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Radar, "Color by team", "radar_color_by_team", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Radar, "North lock", "radar_north_lock", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Radar, "Adv UAV", "adv_uav", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Radar, "Height ticks", "radar_height", R::Bool, {}, 0, 0, 0});

    // ---------------- MISC ----------------
    r.push_back({T::Misc, "Triggerbot (auto fire)", "triggerbot", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "  delay ms", "trigger_delay_ms", R::Float, {}, 0.0f, 400.0f, 10.0f});
    r.push_back({T::Misc, "  visible only", "trigger_visible_only", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "  hold ms", "trigger_hold_ms", R::Float, {}, 10.0f, 150.0f, 5.0f});
    r.push_back({T::Misc, "  gap ms", "trigger_gap_ms", R::Float, {}, 20.0f, 300.0f, 5.0f});
    r.push_back({T::Misc, "Speed hack", "speed_on", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "  speed x", "speed_mult", R::Float, {}, 1.0f, 2.5f, 0.05f});
    r.push_back({T::Misc, "Big jump", "big_jump", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "  jump x", "jump_mult", R::Float, {}, 1.0f, 3.0f, 0.1f});
    r.push_back({T::Misc, "Fly (free fly)", "fly_on", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "Teleport dist m", "teleport_dist", R::Float, {}, 3.0f, 60.0f, 3.0f});
    r.push_back({T::Misc, "Teleport forward now", "_act_tp", R::Action, {}, 0, 0, 0});
    r.push_back({T::Misc, "Hide overlay (END)", "hide_overlay", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "Autosave on change", "menu_autosave", R::Bool, {}, 0, 0, 0});
    r.push_back({T::Misc, "Save settings (F11)", "_act_save", R::Action, {}, 0, 0, 0});
    r.push_back({T::Misc, "Load settings (F12)", "_act_load", R::Action, {}, 0, 0, 0});
    r.push_back({T::Misc, "Reset to defaults", "_act_defaults", R::Action, {}, 0, 0, 0});

    return r;
}

}  // namespace

const std::vector<SchemaRow>& AllRows() {
    static const std::vector<SchemaRow> rows = BuildRows();
    return rows;
}

const std::vector<SchemaRow>& ForTab(Tab tab) {
    static std::map<Tab, std::vector<SchemaRow>> cache;
    auto it = cache.find(tab);
    if (it == cache.end()) {
        std::vector<SchemaRow> list;
        for (const auto& r : AllRows()) {
            if (r.tab == tab) list.push_back(r);
        }
        it = cache.emplace(tab, list).first;
    }
    return it->second;
}

const char* TabName(Tab tab) {
    switch (tab) {
        case Tab::Aimbot: return "AIMBOT";
        case Tab::Visuals: return "VISUALS";
        case Tab::Radar: return "RADAR";
        case Tab::Misc: return "MISC";
    }
    return "?";
}

}  // namespace troy::config
