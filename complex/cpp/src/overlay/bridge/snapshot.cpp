#include "overlay/bridge/snapshot.h"

#include "common/math.h"
#include "common/protocol.h"
#include "nlohmann/json.hpp"

namespace troy::bridge {
namespace {

float Num(const nlohmann::json& j, const char* key, float fallback) {
    const auto it = j.find(key);
    if (it == j.end() || !it->is_number()) return fallback;
    return it->get<float>();
}

int Int(const nlohmann::json& j, const char* key, int fallback) {
    const auto it = j.find(key);
    if (it == j.end() || !it->is_number()) return fallback;
    return it->get<int>();
}

bool Bool(const nlohmann::json& j, const char* key, bool fallback) {
    const auto it = j.find(key);
    if (it == j.end() || !it->is_boolean()) return fallback;
    return it->get<bool>();
}

std::string Str(const nlohmann::json& j, const char* key, const std::string& fallback = "") {
    const auto it = j.find(key);
    if (it == j.end() || !it->is_string()) return fallback;
    return it->get<std::string>();
}

bool ParseVec2(const nlohmann::json& j, const char* key, float out[2]) {
    const auto it = j.find(key);
    if (it == j.end() || !it->is_array() || it->size() < 2) return false;
    if (!(*it)[0].is_number() || !(*it)[1].is_number()) return false;
    out[0] = (*it)[0].get<float>();
    out[1] = (*it)[1].get<float>();
    return true;
}

}  // namespace

bool ParseFrame(const std::string& line, Snapshot& out, std::string* error) {
    try {
        const nlohmann::json j = nlohmann::json::parse(line);
        if (!j.is_object()) {
            if (error) *error = "not an object";
            return false;
        }
        const auto type_it = j.find("t");
        if (type_it == j.end() || !type_it->is_string()) {
            if (error) *error = "missing type";
            return false;
        }
        const std::string type = type_it->get<std::string>();
        if (type != protocol::kMsgFrame) {
            // other message kinds are ignored silently (dump/hello handled by their own consumers)
            return false;
        }

        Snapshot s;
        s.valid = true;
        s.seq = static_cast<unsigned long long>(j.value("seq", 0ULL));
        s.ts = j.value("ts", 0.0);
        s.game_state = Int(j, "gs", 0);
        s.hp = Int(j, "hp", 0);
        s.max_hp = Int(j, "mhp", 0);
        s.firing = Bool(j, "fire", false);
        s.suppressed = Bool(j, "hidden", false);
        s.cam_yaw = Num(j, "yaw", 0.0f);
        s.cam_pitch = Num(j, "pitch", 0.0f);

        if (j.contains("weapon") && j["weapon"].is_object()) {
            const auto& w = j["weapon"];
            s.weapon_name = Str(w, "name");
            s.gun_type = Int(w, "gt", -1);
            s.item_id = Int(w, "iid", 0);
        }
        if (j.contains("aim") && j["aim"].is_object()) {
            const auto& a = j["aim"];
            s.aim_active = Bool(a, "active", false);
            s.aim_target = Int(a, "target", 0);
            s.aim_ticks = static_cast<unsigned long long>(a.value("ticks", 0ULL));
            s.aim_dyaw_deg = Num(a, "dyaw", 0.0f);
            s.aim_dpitch_deg = Num(a, "dpitch", 0.0f);
            s.aim_lead_s = Num(a, "lead", 0.0f);
        }
        if (j.contains("counts") && j["counts"].is_object()) {
            const auto& c = j["counts"];
            s.count_enemy = Int(c, "enemy", 0);
            s.count_visible = Int(c, "vis", 0);
            s.count_team = Int(c, "team", 0);
            s.count_xray = Int(c, "xray", 0);
        }

        if (j.contains("entities") && j["entities"].is_array()) {
            for (const auto& e : j["entities"]) {
                if (!e.is_object() || static_cast<int>(s.entities.size()) >= protocol::kMaxEntities) continue;
                EntityView v;
                v.id = Int(e, "id", 0);
                v.team = Bool(e, "team", false);
                v.visible = Bool(e, "vis", true);
                v.downed = Bool(e, "downed", false);
                v.hp = Int(e, "hp", 0);
                v.max_hp = Int(e, "mhp", 0);
                v.dist_m = Num(e, "d", 0.0f);
                v.name = Str(e, "name");
                v.weapon = Str(e, "weapon");
                float box[4];
                if (ParseVec2(e, "bmin", &box[0]) && ParseVec2(e, "bmax", &box[2])) {
                    v.has_box = true;
                    v.box[0] = box[0]; v.box[1] = box[1];
                    v.box[2] = box[2]; v.box[3] = box[3];
                }
                if (ParseVec2(e, "edge", v.edge)) v.has_edge = true;
                if (ParseVec2(e, "radar", v.radar)) v.has_radar = true;
                if (ParseVec2(e, "facing", v.facing)) v.has_facing = true;
                v.height_delta = Num(e, "hdy", 0.0f);
                s.entities.push_back(v);
            }
        }
        if (j.contains("items") && j["items"].is_array()) {
            for (const auto& it : j["items"]) {
                if (!it.is_object() || static_cast<int>(s.items.size()) >= protocol::kMaxItems) continue;
                ItemView v;
                v.kind = Str(it, "kind");
                v.label = Str(it, "label");
                v.dist_m = Num(it, "d", 0.0f);
                v.x = Num(it, "x", 0.0f);
                v.y = Num(it, "y", 0.0f);
                v.rarity = Int(it, "rarity", 4);
                s.items.push_back(v);
            }
        }
        if (j.contains("hits") && j["hits"].is_array()) {
            for (const auto& h : j["hits"]) {
                if (!h.is_object() || static_cast<int>(s.hits.size()) >= protocol::kMaxHits) continue;
                HitView v;
                v.ts = h.value("ts", 0.0);
                v.id = Int(h, "id", 0);
                v.delta = Int(h, "delta", 0);
                v.hp = Int(h, "hp", 0);
                v.max_hp = Int(h, "mhp", 0);
                v.text = Str(h, "text");
                s.hits.push_back(v);
            }
        }

        out = std::move(s);
        return true;
    } catch (const std::exception& ex) {
        if (error) *error = ex.what();
        return false;
    }
}

}  // namespace troy::bridge
