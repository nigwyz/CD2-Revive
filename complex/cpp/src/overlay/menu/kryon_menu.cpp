#include "overlay/menu/kryon_menu.h"

#include "imgui.h"
#include "overlay/config/settings.h"
#include "overlay/config/settings_io.h"
#include "overlay/input/hotkeys.h"
#include "overlay/menu/ibm_plex_sans_ttf.h"
#include "overlay/state.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace troy::menu {
namespace {

using config::Store;
using config::Value;

// ---------------------------------------------------------------- palette (matches kryon.best /assets/home182.css)
const ImU32 C_WIN_BG = IM_COL32(7, 12, 22, 255);       // #070c16
const ImU32 C_WIN_BORDER = IM_COL32(36, 54, 82, 255);  // #243652
const ImU32 C_INNER_BG = IM_COL32(11, 18, 32, 255);    // #0b1220
const ImU32 C_INNER_BORDER = IM_COL32(31, 48, 75, 255); // #1f304b
const ImU32 C_GROUP_BG = IM_COL32(15, 25, 44, 255);    // #0f192c
const ImU32 C_FIELD_BG = IM_COL32(17, 28, 48, 255);    // #111c30
const ImU32 C_FIELD_BORDER = IM_COL32(34, 51, 79, 255); // #22334f
const ImU32 C_BOX_BORDER = IM_COL32(51, 75, 112, 255); // #334b70
const ImU32 C_ACCENT = IM_COL32(125, 180, 255, 255);   // #7db4ff
const ImU32 C_GREEN = IM_COL32(52, 211, 153, 255);     // #34d399
const ImU32 C_TEXT = IM_COL32(237, 242, 248, 255);     // #edf2f8
const ImU32 C_BRIGHT = IM_COL32(244, 247, 251, 255);   // #f4f7fb
const ImU32 C_MUTED = IM_COL32(143, 163, 190, 255);    // #8fa3be
const ImU32 C_SLIDER_VAL = IM_COL32(147, 197, 253, 255); // #93c5fd
const ImU32 C_PROFILE_LINE = IM_COL32(25, 38, 60, 255); // #19263c
const ImU32 C_TRACK = IM_COL32(133, 133, 133, 255);    // #858585
const ImU32 C_BEZIER_BG = IM_COL32(6, 12, 22, 255);    // #060c16
const ImU32 C_BEZIER_GRID = IM_COL32(19, 31, 51, 255); // grid lines (blended #162238)
const ImU32 C_BEZIER_DIAG = IM_COL32(40, 60, 94, 255); // #283c5e
const ImU32 C_CHECK = IM_COL32(4, 9, 20, 255);         // #040914
const ImU32 C_CHIP_CAP_BG = IM_COL32(24, 48, 85, 255); // #183055
const ImU32 C_SWATCH[9] = {
    IM_COL32(125, 180, 255, 255), IM_COL32(56, 189, 248, 255), IM_COL32(52, 211, 153, 255),
    IM_COL32(251, 113, 133, 255), IM_COL32(9, 17, 31, 255),    IM_COL32(245, 158, 11, 255),
    IM_COL32(45, 212, 191, 255),  IM_COL32(148, 163, 184, 255), IM_COL32(186, 230, 253, 255)};
enum Swatch { SW_VIOLET = 0, SW_CYAN, SW_GREEN, SW_RED, SW_DARK, SW_AMBER, SW_TEAL, SW_SLATE, SW_LILAC };

constexpr float kMenuW = 860.0f;
// ImGui sizes a font by its ascent+descent, CSS font-size is the em square (IBM Plex Sans = 1.30 em).
constexpr float kEm = 1.30f;
constexpr float kLineH115 = 11.5f * 1.55f;
constexpr float kLineH11 = 11.0f * 1.55f;
constexpr float kLineH13 = 13.0f * 1.55f;

// ---------------------------------------------------------------- fonts
ImFont* g_f11 = nullptr;
ImFont* g_f115 = nullptr;
ImFont* g_f12 = nullptr;
ImFont* g_f13 = nullptr;
bool g_fonts_ready = false;

ImFont* FontFor(float size) {
    if (size <= 11.1f) return g_f11 ? g_f11 : ImGui::GetFont();
    if (size >= 12.9f) return g_f13 ? g_f13 : ImGui::GetFont();
    if (size >= 12.2f) return g_f12 ? g_f12 : ImGui::GetFont();
    return g_f115 ? g_f115 : ImGui::GetFont();
}

// ---------------------------------------------------------------- ui state
struct UiState {
    int tab = 0;
    std::string capture_key;
    bool capture_armed = false;
    int bz_drag = -1;

    // combo dropdown
    std::string combo_key;
    std::vector<std::string> combo_opts;
    int combo_cur = 0;
    float combo_x = 0, combo_y = 0, combo_w = 0, combo_sc = 1.0f;

    // scale used by the current frame (menu + modals + dropdowns)
    float sc = 1.0f;
    bool synced = false;

    // modals: "", "aim", "opacity", "loot", "privacy", "profiles", "presets", "share"
    std::string modal;

    // toast
    std::string toast_title, toast_body;
    double toast_until = 0.0;

    std::vector<std::function<void()>> pending;

    // misc hotkey scroll
    float hk_scroll = 0.0f;
};
UiState g_ui;

void SetupStyle(ImGuiStyle& s) {
    s.WindowPadding = ImVec2(0, 0);
    s.WindowBorderSize = 0.0f;
    s.WindowRounding = 0.0f;
    s.FramePadding = ImVec2(0, 0);
    s.ItemSpacing = ImVec2(0, 0);
    s.ItemInnerSpacing = ImVec2(0, 0);
    s.ScrollbarSize = 0.0f;
    s.WindowTitleAlign = ImVec2(0, 0);
}

void SaveNow(state::Runtime& rt) {
    if (rt.settings.GetBool("menu_autosave", true) && !rt.settings_path.empty()) {
        config::SaveFile(rt.settings, rt.settings_path);
        rt.settings.ClearDirty();
    }
}

// ---------------------------------------------------------------- setting helpers
bool GetB(state::Runtime& rt, const char* key) { return rt.settings.GetBool(key); }
float GetF(state::Runtime& rt, const char* key) { return rt.settings.GetFloat(key); }
int GetI(state::Runtime& rt, const char* key) { return rt.settings.GetInt(key); }
std::string GetS(state::Runtime& rt, const char* key) { return rt.settings.GetString(key); }

// Mirrors important steps onto the real TROY engine keys so the menu actually drives the cheat.
void ApplyReal(state::Runtime& rt, const std::string& key, int ival = -1) {
    auto& s = rt.settings;
    if (key == "aim_en") s.SetBool("aimbot", s.GetBool("aim_en"), false);
    else if (key == "aim_vis") s.SetBool("aim_visible_only", s.GetBool("aim_vis"), false);
    else if (key == "aim_norec") s.SetBool("no_recoil", s.GetBool("aim_norec"), false);
    else if (key == "aim_nospr") s.SetBool("no_spread", s.GetBool("aim_nospr"), false);
    else if (key == "aim_fov") s.SetFloat("aim_fov_px", s.GetFloat("aim_fov") * 4.0f, false);
    else if (key == "aim_prio_sel") {
        const char* v = ival == 1 ? "dist" : (ival == 2 ? "hp" : "fov");
        s.SetString("aim_priority", v, false);
    } else if (key == "aim_bone_sel") {
        const char* v = ival == 1 ? "chest" : "head";
        s.SetString("aim_bone", v, false);
    } else if (key == "trig_en") s.SetBool("triggerbot", s.GetBool("trig_en"), false);
    else if (key == "trig_del") s.SetFloat("trigger_delay_ms", s.GetFloat("trig_del"), false);
    else if (key == "trig_max") s.SetFloat("aim_dist", s.GetFloat("trig_max"), false);
    else if (key == "draw_fov") s.SetBool("show_fov_circle", s.GetBool("draw_fov"), false);
    else if (key == "vis_box") s.SetBool("show_box", s.GetBool("vis_box"), false);
    else if (key == "vis_boxfill") s.SetBool("box_fill", s.GetBool("vis_boxfill"), false);
    else if (key == "vis_skel") s.SetBool("show_skeleton", s.GetBool("vis_skel"), false);
    else if (key == "vis_line") s.SetBool("show_line", s.GetBool("vis_line"), false);
    else if (key == "vis_dist") s.SetBool("show_distance", s.GetBool("vis_dist"), false);
    else if (key == "vis_hp") s.SetBool("show_hp", s.GetBool("vis_hp"), false);
    else if (key == "vis_wep") s.SetBool("show_enemy_weapon", s.GetBool("vis_wep"), false);
    else if (key == "rad_en") s.SetBool("radar", s.GetBool("rad_en"), false);
    else if (key == "rad_rng") s.SetFloat("radar_range_m", s.GetFloat("rad_rng"), false);
    else if (key == "rad_sz") s.SetFloat("radar_size", s.GetFloat("rad_sz"), false);
    else if (key == "arr_en") s.SetBool("show_edge", s.GetBool("arr_en"), false);
    else if (key == "wesp_air") s.SetBool("show_airdrop", s.GetBool("wesp_air"), false);
    else if (key == "wesp_veh") s.SetBool("show_vehicle", s.GetBool("wesp_veh"), false);
    else if (key == "wesp_chest") s.SetBool("show_chest", s.GetBool("wesp_chest"), false);
    else if (key == "wesp_dead") s.SetBool("show_deadbox", s.GetBool("wesp_dead"), false);
    else if (key == "item_rng") s.SetFloat("max_drop_dist", s.GetFloat("item_rng"), false);
    else if (key == "hud_minihud") s.SetBool("hide_overlay", false, false);
    else if (key == "stream_en") s.SetBool("stream_proof", s.GetBool("stream_en"), false);
}

// ---------------------------------------------------------------- drawing primitives
struct Ui {
    ImDrawList* dl = nullptr;
    float ox = 0.0f, oy = 0.0f;  // local -> screen offset (physical pixels)
    float sc = 1.0f;             // logical -> physical scale (fit to the game viewport)
    bool measure = false;

    static float Snap(float v) { return std::floor(v + 0.5f); }
    float PX(float x) const { return std::floor(ox + x * sc + 0.5f); }
    float PY(float y) const { return std::floor(oy + y * sc + 0.5f); }
    // Mouse position in logical coordinates (for sliders / curve dragging).
    float MouseX() const { return (ImGui::GetIO().MousePos.x - ox) / sc; }
    float MouseY() const { return (ImGui::GetIO().MousePos.y - oy) / sc; }

    void Rect(float x0, float y0, float x1, float y1, ImU32 col, float r = 0.0f) const {
        if (measure || !dl) return;
        dl->AddRectFilled(ImVec2(PX(x0), PY(y0)), ImVec2(PX(x1), PY(y1)), col, r * sc);
    }
    void Box(float x0, float y0, float x1, float y1, ImU32 fill, ImU32 border, float r) const {
        if (measure || !dl) return;
        // border = outer rounded rect filled with border colour, then the fill inset by 1 physical px
        const float ax = PX(x0), ay = PY(y0), bx = PX(x1), by = PY(y1);
        if (bx - ax < 2.0f || by - ay < 2.0f) return;
        const float rs = r * sc;
        dl->AddRectFilled(ImVec2(ax, ay), ImVec2(bx, by), border, rs);
        dl->AddRectFilled(ImVec2(ax + 1.0f, ay + 1.0f), ImVec2(bx - 1.0f, by - 1.0f), fill, rs > 1.5f ? rs - 1.0f : 0.0f);
    }
    void HLine(float x0, float x1, float y, ImU32 col) const {
        if (measure || !dl) return;
        const float ax = PX(x0), bx = PX(x1), ay = PY(y);
        dl->AddRectFilled(ImVec2(ax, ay), ImVec2(bx, ay + 1.0f), col);
    }
    void VLine(float x, float y0, float y1, ImU32 col) const {
        if (measure || !dl) return;
        const float ax = PX(x), ay = PY(y0), by = PY(y1);
        dl->AddRectFilled(ImVec2(ax, ay), ImVec2(ax + 1.0f, by), col);
    }
    void Line(float x0, float y0, float x1, float y1, ImU32 col, float th) const {
        if (measure || !dl) return;
        dl->AddLine(ImVec2(ox + x0 * sc, oy + y0 * sc), ImVec2(ox + x1 * sc, oy + y1 * sc), col,
                    th * sc > 1.0f ? th * sc : 1.0f);
    }
    void Circle(float cx, float cy, float r, ImU32 col) const {
        if (measure || !dl) return;
        dl->AddCircleFilled(ImVec2(ox + cx * sc, oy + cy * sc), r * sc, col, 24);
    }

    // Logical text width (layout is always done in logical units; sc only scales the output).
    float TextW(float size, const char* text, bool bold = false) const {
        ImFont* f = FontFor(size);
        if (!f) return static_cast<float>(std::strlen(text)) * size * 0.55f;
        float w = f->CalcTextSizeA(size * kEm, 1e9f, 0.0f, text, nullptr).x;
        return w + (bold ? 0.35f : 0.0f);
    }

    // Draws text with its CSS baseline inside a line box starting at line_top with height line_h.
    // align: 0 = left at x, 1 = centered in [x, x+w], 2 = right-aligned at x+w.
    void TextLine(float x, float line_top, float line_h, float size, ImU32 col, const char* text,
                  bool bold = false, int align = 0, float w = 0.0f) const {
        if (measure || !dl || !text || !*text) return;
        ImFont* f = FontFor(size);
        if (!f) return;
        const float base_px = size * kEm;
        const float tw = f->CalcTextSizeA(base_px, 1e9f, 0.0f, text, nullptr).x;
        if (align == 1) x = x + (w - tw) * 0.5f;
        else if (align == 2) x = x + w - tw;
        // CSS line box: content area = 1.3em, baseline at 1.025em from its top, centered in line box.
        const float baseline = line_top + (line_h - 1.3f * size) * 0.5f + 1.025f * size;
        const float py = baseline - f->Ascent;
        dl->AddText(f, base_px * sc, ImVec2(ox + x * sc, oy + py * sc), col, text);
        if (bold) dl->AddText(f, base_px * sc, ImVec2(ox + x * sc + 0.5f * sc, oy + py * sc), col, text);
    }

    void TextMid(float x, float box_top, float box_h, float size, ImU32 col, const char* text,
                 bool bold = false, int align = 0, float w = 0.0f) const {
        TextLine(x, box_top, box_h, size, col, text, bold, align, w);
    }

    bool Hit(const char* id, float x, float y, float w, float h, bool* hovered = nullptr,
             bool* active = nullptr, bool* clicked = nullptr) const {
        if (measure || !dl) return false;
        ImGui::SetCursorScreenPos(ImVec2(ox + x * sc, oy + y * sc));
        ImGui::InvisibleButton(id, ImVec2(std::max(1.0f, w * sc), std::max(1.0f, h * sc)));
        if (hovered) *hovered = ImGui::IsItemHovered();
        if (active) *active = ImGui::IsItemActive();
        const bool c = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        if (clicked) *clicked = c;
        return c;
    }
    bool Hovered() const {
        if (measure || !dl) return false;
        return ImGui::IsItemHovered();
    }
    bool Active() const {
        if (measure || !dl) return false;
        return ImGui::IsItemActive();
    }
};

struct Flow {
    Ui& u;
    float x, y, w;
    float gap = 6.0f;
};

const char* VkShort(int vk) {
    switch (vk) {
        case 0: return "---";
        case 1: return "m1";
        case 2: return "m2";
        case 4: return "m3";
        case 5: return "m4";
        case 6: return "m5";
        case VK_BACK: return "---";
        case VK_TAB: return "tab";
        case VK_RETURN: return "ent";
        case VK_SHIFT: return "shf";
        case VK_CONTROL: return "ctl";
        case VK_MENU: return "alt";
        case VK_ESCAPE: return "esc";
        case VK_SPACE: return "spc";
        case VK_DELETE: return "---";
        default: break;
    }
    static char buf[8];
    if (vk >= VK_F1 && vk <= VK_F12) {
        std::snprintf(buf, sizeof(buf), "F%d", vk - VK_F1 + 1);
        return buf;
    }
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) {
        buf[0] = static_cast<char>(vk);
        buf[1] = 0;
        return buf;
    }
    std::snprintf(buf, sizeof(buf), "0x%02X", vk);
    return buf;
}

void Toast(const char* title, const char* body) {
    g_ui.toast_title = title;
    g_ui.toast_body = body;
    g_ui.toast_until = state::Get().now + 3.2;
}

// ---------------------------------------------------------------- widgets
void ToggleNow(state::Runtime& rt, const char* key) {
    const bool v = !GetB(rt, key);
    rt.settings.SetBool(key, v);
    ApplyReal(rt, key);
    SaveNow(rt);
}

float RowCheck(state::Runtime& rt, Ui& u, Flow& f, const char* key, const char* label, int swatch = -1) {
    const float top = f.y;
    const float h = kLineH115 + 2.0f;
    if (!u.measure) {
        bool hov = false;
        const bool clicked = u.Hit(key, f.x, top, f.w, h, &hov, nullptr);
        if (clicked) {
            const std::string k = key;
            g_ui.pending.push_back([&rt, k] { ToggleNow(rt, k.c_str()); });
        }
        const bool v = GetB(rt, key);
        const float bx = std::floor(f.x + 0.5f);
        const float by = std::floor(top + (h - 13.0f) * 0.5f + 1.0f);
        u.Box(bx, by, bx + 13.0f, by + 13.0f, v ? C_ACCENT : C_FIELD_BG, v ? C_ACCENT : C_BOX_BORDER, 2.0f);
        if (v) {
            // CSS check mark: 3x7 border rotated 45deg
            const float px = bx + 3.4f, py = by + 7.2f, S = u.sc;
            const ImVec2 a(u.ox + px * S, u.oy + py * S), b(u.ox + (px + 2.5f) * S, u.oy + (py + 2.6f) * S),
                c(u.ox + (px + 6.8f) * S, u.oy + (py - 2.4f) * S);
            u.dl->AddLine(a, b, C_CHECK, 1.8f * S);
            u.dl->AddLine(b, c, C_CHECK, 1.8f * S);
        }
        u.TextLine(f.x + 20.0f, top, h, 11.5f, C_TEXT, label, false);
        if (swatch >= 0) {
            const float sx = f.x + f.w - 16.0f;
            const float sy = top + (h - 11.0f) * 0.5f;
            u.Box(sx, sy, sx + 16.0f, sy + 11.0f, C_SWATCH[swatch], C_BOX_BORDER, 2.0f);
        }
    }
    f.y = top + h + f.gap;
    return top;
}

float RowSwatch(Ui& u, Flow& f, const char* label, int swatch, bool accent = false) {
    const float top = f.y;
    const float h = kLineH115 + 2.0f;
    if (!u.measure) {
        u.TextLine(f.x, top, h, 11.5f, accent ? C_ACCENT : C_TEXT, label, false);
        if (swatch >= 0) {
            const float sx = f.x + f.w - 16.0f;
            const float sy = top + (h - 11.0f) * 0.5f;
            u.Box(sx, sy, sx + 16.0f, sy + 11.0f, C_SWATCH[swatch], C_BOX_BORDER, 2.0f);
        }
    }
    f.y = top + h + f.gap;
    return top;
}

void RowKey(state::Runtime& rt, Ui& u, Flow& f, const char* key, const char* label) {
    const float top = f.y;
    const float chip_h = kLineH11 + 4.0f + 2.0f;  // 23.05
    const bool cap = g_ui.capture_key == key;
    const std::string val = GetS(rt, key);
    const char* shown = cap ? "..." : val.c_str();
    const float chip_w = std::max(40.0f, u.TextW(11.0f, shown) + 14.0f + 2.0f);
    const float cx = f.x + f.w - chip_w;
    if (!u.measure) {
        bool hov = false;
        const bool clicked = u.Hit(key, cx, top, chip_w, chip_h, &hov, nullptr);
        if (clicked) {
            if (g_ui.capture_key == key) {
                g_ui.capture_key.clear();
            } else {
                g_ui.capture_key = key;
                g_ui.capture_armed = false;
            }
        }
        u.TextLine(f.x, top, chip_h, 11.5f, C_TEXT, label, false);
        u.Box(cx, top, cx + chip_w, top + chip_h, cap ? C_CHIP_CAP_BG : C_FIELD_BG,
              cap ? C_ACCENT : C_FIELD_BORDER, 2.0f);
        u.TextLine(cx, top, chip_h, 11.0f, cap ? IM_COL32(255, 255, 255, 255) : C_ACCENT, shown, false, 1, chip_w);
    }
    f.y = top + chip_h + f.gap;
}

float RowSlider(state::Runtime& rt, Ui& u, Flow& f, const char* key, const char* label, float mn, float mx,
                const char* unit) {
    const float top = f.y;
    const float head_h = kLineH115;      // 17.825
    const float ctrl_top = top + head_h + 3.0f;
    const float ctrl_h = 8.0f;           // 2 + 4 + 2 (browser range margins)
    const float cy = ctrl_top + 4.0f;    // thumb / track center
    const float h = head_h + 3.0f + ctrl_h;

    float v = GetF(rt, key);
    if (v < mn) v = mn;
    if (v > mx) v = mx;

    const float tx0 = f.x + 3.0f, tx1 = f.x + f.w - 1.0f;
    const float tmin = tx0 + 8.0f, tmax = tx1 - 8.0f;

    if (!u.measure) {
        bool active = false;
        u.Hit(key, f.x, ctrl_top - 2.0f, f.w, 12.0f, nullptr, &active, nullptr);
        if (active && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            const float mxs = u.MouseX();
            float nf = (mxs - tmin) / (tmax - tmin);
            nf = nf < 0.0f ? 0.0f : (nf > 1.0f ? 1.0f : nf);
            const float nv = mn + std::round(nf * (mx - mn));
            if (nv != v) {
                v = nv;
                rt.settings.SetFloat(key, v);
                ApplyReal(rt, key);
            }
        }
        if (ImGui::IsItemDeactivated()) SaveNow(rt);

        char vbuf[48];
        std::snprintf(vbuf, sizeof(vbuf), "%d%s", static_cast<int>(std::lround(v)), unit);
        u.TextLine(f.x, top, head_h, 11.5f, C_TEXT, label, false);
        u.TextLine(f.x, top, head_h, 11.5f, C_SLIDER_VAL, vbuf, true, 2, f.w);

        const float tf2 = (mx > mn) ? (v - mn) / (mx - mn) : 0.0f;
        const float th2 = tmin + tf2 * (tmax - tmin);
        // track
        u.Rect(tx0, cy - 2.0f, tx1, cy + 2.0f, C_TRACK, 2.0f);
        u.Rect(tx0, cy - 2.0f, th2, cy + 2.0f, C_ACCENT, 2.0f);
        u.Circle(th2, cy, 7.5f, C_ACCENT);
    }
    f.y = top + h + f.gap;
    return top;
}

float RowSelect(state::Runtime& rt, Ui& u, Flow& f, const char* key, const char* label,
                const std::vector<const char*>& opts, float forced_w = -1.0f, const char* id_override = nullptr) {
    const float top = f.y;
    float y = top;
    if (label) {
        if (!u.measure) u.TextLine(f.x, y, kLineH115, 11.5f, C_TEXT, label, false);
        y += kLineH115 + 3.0f;
    }
    const float box_top = y;
    const float box_h = 27.0f;
    const float bw = forced_w > 0.0f ? forced_w : f.w;
    const int cur = std::clamp(GetI(rt, key), 0, static_cast<int>(opts.size()) - 1);
    if (!u.measure) {
        bool hov = false;
        const bool clicked = u.Hit(id_override ? id_override : key, f.x, box_top, bw, box_h, &hov, nullptr);
        if (clicked) {
            g_ui.combo_key = key;
            g_ui.combo_opts.clear();
            for (const char* o : opts) g_ui.combo_opts.push_back(o);
            g_ui.combo_cur = cur;
            g_ui.combo_x = u.ox + f.x * u.sc;
            g_ui.combo_y = u.oy + (box_top + box_h + 2.0f) * u.sc;
            g_ui.combo_w = bw * u.sc;
            g_ui.combo_sc = u.sc;
        }
        u.Box(f.x, box_top, f.x + bw, box_top + box_h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        u.TextLine(f.x + 9.0f, box_top, box_h, 11.5f, C_BRIGHT, opts[static_cast<size_t>(cur)], false);
        // chevron
        const float acx = f.x + bw - 16.0f, acy = box_top + box_h * 0.5f + 0.5f;
        u.Line(acx - 4.5f, acy - 2.0f, acx, acy + 2.5f, C_TEXT, 1.6f);
        u.Line(acx, acy + 2.5f, acx + 4.5f, acy - 2.0f, C_TEXT, 1.6f);
    }
    f.y = box_top + box_h + f.gap;
    return top;
}

float RowButton(Ui& u, Flow& f, const char* label, const std::function<void()>& on_click, const char* id = nullptr) {
    const float top = f.y;
    const float h = kLineH115 + 10.0f + 2.0f;  // 29.825
    if (!u.measure) {
        bool hov = false;
        const bool clicked = u.Hit(id ? id : label, f.x, top, f.w, h, &hov, nullptr);
        if (clicked && on_click) on_click();
        u.Box(f.x, top, f.x + f.w, top + h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        u.TextLine(f.x, top, h, 11.5f, C_TEXT, label, false, 1, f.w);
    }
    f.y = top + h + f.gap;
    return top;
}

void RowButtonInline(Ui& u, Flow& f, const std::vector<std::pair<const char*, std::function<void()>>>& btns) {
    const float top = f.y;
    const float h = kLineH115 + 10.0f + 2.0f;
    const int n = static_cast<int>(btns.size());
    float x = f.x;
    for (int i = 0; i < n; ++i) {
        const float w = u.TextW(11.5f, btns[static_cast<size_t>(i)].first) + 20.0f + 2.0f;
        if (!u.measure) {
            bool hov = false;
            const bool clicked = u.Hit(btns[static_cast<size_t>(i)].first, x, top, w, h, &hov, nullptr);
            if (clicked && btns[static_cast<size_t>(i)].second) btns[static_cast<size_t>(i)].second();
            u.Box(x, top, x + w, top + h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
            u.TextLine(x, top, h, 11.5f, C_TEXT, btns[static_cast<size_t>(i)].first, false, 1, w);
        }
        x += w + 6.0f;
    }
    f.y = top + h + f.gap;
}

float RowNote(Ui& u, Flow& f, const char* text) {
    const float top = f.y;
    const float lh = 11.0f * 1.45f;  // 15.95
    // wrap on spaces
    std::vector<std::string> lines;
    std::string cur;
    const std::string src(text);
    size_t i = 0;
    while (i < src.size()) {
        size_t sp = src.find(' ', i);
        const std::string word = src.substr(i, sp == std::string::npos ? std::string::npos : sp - i);
        const std::string test = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && u.TextW(11.0f, test.c_str()) > f.w) {
            lines.push_back(cur);
            cur = word;
        } else {
            cur = test;
        }
        if (sp == std::string::npos) break;
        i = sp + 1;
    }
    if (!cur.empty()) lines.push_back(cur);
    if (!u.measure) {
        float y = top;
        for (const auto& l : lines) {
            u.TextLine(f.x, y, lh, 11.0f, C_MUTED, l.c_str(), false);
            y += lh;
        }
    }
    const float h = lines.empty() ? lh : static_cast<float>(lines.size()) * lh;
    f.y = top + h + f.gap;
    return top;
}

// A titled .v2-group box. body() receives a Flow already positioned inside the group's padding.
float Group(Ui& u, Flow& col, const char* title, const std::function<void(Flow&)>& body) {
    const float x0 = col.x, w = col.w;
    const float y0 = col.y;
    const float content_top = y0 + 14.0f;   // border 1 + padding-top 13
    const float cx = x0 + 12.0f, cw = w - 24.0f;  // border 1 + padding 11 on each side

    // ---- measure pass
    const bool prev = u.measure;
    u.measure = true;
    Flow m{u, cx, content_top, cw};
    body(m);
    const float content_bottom = m.y - m.gap;
    u.measure = prev;
    const float y1 = std::round(content_bottom + 11.0f);  // padding-bottom 10 + border 1, pixel snapped

    if (!u.measure) {
        const float ry0 = std::round(y0), ry1 = y1;
        u.Box(x0, ry0, x0 + w, ry1, C_GROUP_BG, C_INNER_BORDER, 3.0f);
        // group title patch (absolute top -8, left 9, padding 0 5)
        const float tw = u.TextW(11.0f, title, true);
        const float tx = x0 + 9.0f, ty = ry0 - 8.0f;
        const float th = kLineH11;
        u.Rect(tx - 5.0f, ty, tx + tw + 5.0f, ty + th, C_GROUP_BG);
        u.TextLine(tx, ty, th, 11.0f, C_TEXT, title, true);

        Flow d{u, cx, content_top, cw};
        body(d);
    }
    col.y = y1 + 10.0f;
    return y1;
}

// Nested .v2-sub block: border-left 1px #22334f, padding-left 8px.
float Sub(Ui& u, Flow& f, const std::function<void(Flow&)>& body) {
    const float top = f.y;
    Flow sf{u, f.x + 9.0f, top, f.w - 9.0f};
    body(sf);
    const float bottom = sf.y - sf.gap;
    if (!u.measure) {
        u.Rect(f.x, top, f.x + 1.0f, bottom, C_FIELD_BORDER);
    }
    const float h = bottom - top;
    f.y = bottom + f.gap;
    return h;
}

// Quadratic / Cubic Bezier editor (viewBox 0 0 260 140 drawn 1:1, centered in the box).
void RowBezier(state::Runtime& rt, Ui& u, Flow& f) {
    const float top = f.y;
    const float h = 150.0f;
    const float gx0 = f.x + 5.0f + ((f.w - 10.0f) - 260.0f) * 0.5f;
    const float gy0 = top + 5.0f;
    const bool cubic = GetS(rt, "curve_mode") == "cubic";
    float x1 = GetF(rt, "bez_x1"), y1 = GetF(rt, "bez_y1");
    float x2 = GetF(rt, "bez_x2"), y2 = GetF(rt, "bez_y2");

    auto sx = [&](float nx) { return gx0 + 16.0f + nx * 228.0f; };
    auto sy = [&](float ny) { return gy0 + 124.0f - ny * 108.0f; };

    if (!u.measure) {
        u.Box(f.x, top, f.x + f.w, top + h, C_BEZIER_BG, C_INNER_BORDER, 2.0f);
        // grid lines (x 16..244 step 28.5, y 16..124 step 13.5)
        for (int i = 0; i <= 8; ++i) {
            const float gx = std::round(gx0 + 16.0f + i * 28.5f);
            u.Rect(gx, gy0 + 16.0f, gx + 1.0f, gy0 + 124.0f, C_BEZIER_GRID);
            const float gy = std::round(gy0 + 16.0f + i * 13.5f);
            u.Rect(gx0 + 16.0f, gy, gx0 + 244.0f, gy + 1.0f, C_BEZIER_GRID);
        }
        // diagonal
        u.Line(gx0 + 16.0f, gy0 + 124.0f, gx0 + 244.0f, gy0 + 16.0f, C_BEZIER_DIAG, 1.0f);
        auto PH = [&](float lx, float ly) { return ImVec2(u.ox + lx * u.sc, u.oy + ly * u.sc); };
        const ImVec2 p0 = PH(gx0 + 16.0f, gy0 + 124.0f);
        const ImVec2 p3 = PH(gx0 + 244.0f, gy0 + 16.0f);
        const ImVec2 c1 = PH(sx(x1), sy(y1));
        const ImVec2 c2 = PH(sx(x2), sy(y2));
        const ImU32 guide = IM_COL32(125, 180, 255, 107);
        const float th1 = u.sc > 1.0f ? u.sc : 1.0f;
        u.dl->AddLine(p0, c1, guide, th1);
        if (cubic) {
            u.dl->AddLine(p3, c2, guide, th1);
            u.dl->AddBezierCubic(p0, c1, c2, p3, C_ACCENT, 1.8f * u.sc);
        } else {
            u.dl->AddLine(c1, p3, guide, th1);
            u.dl->AddBezierQuadratic(p0, c1, p3, C_ACCENT, 1.8f * u.sc);
        }
        // endpoints
        auto sq = [&](float cx, float cy, float size, ImU32 fill, ImU32 bd) {
            const float h2 = size * 0.5f;
            if (bd) u.Box(cx - h2, cy - h2, cx + h2, cy + h2, fill, bd, 0.0f);
            else u.Rect(cx - h2, cy - h2, cx + h2, cy + h2, fill);
        };
        sq(gx0 + 16.0f, gy0 + 124.0f, 6.0f, C_BRIGHT, 0);
        sq(gx0 + 244.0f, gy0 + 16.0f, 6.0f, C_BRIGHT, 0);
        sq(sx(x1), sy(y1), 12.0f, C_GROUP_BG, C_ACCENT);
        sq(sx(x1), sy(y1), 4.0f, C_ACCENT, 0);
        if (cubic) {
            sq(sx(x2), sy(y2), 12.0f, C_GROUP_BG, C_ACCENT);
            sq(sx(x2), sy(y2), 4.0f, C_ACCENT, 0);
        }

        // interaction
        u.Hit("##bezier_area", f.x, top, f.w, h, nullptr, nullptr, nullptr);
        const bool act = ImGui::IsItemActive();
        const bool actd = ImGui::IsItemActivated();
        const bool deact = ImGui::IsItemDeactivated();
        if (actd) {
            const float mx = u.MouseX() - gx0, my = u.MouseY() - gy0;
            const float h1x = sx(x1), h1y = sy(y1);
            float best = (mx - h1x) * (mx - h1x) + (my - h1y) * (my - h1y);
            g_ui.bz_drag = 0;
            if (cubic) {
                const float h2x = sx(x2), h2y = sy(y2);
                const float d2 = (mx - h2x) * (mx - h2x) + (my - h2y) * (my - h2y);
                if (d2 < best) {
                    best = d2;
                    g_ui.bz_drag = 1;
                }
            }
        }
        if (act && g_ui.bz_drag >= 0) {
            const float mx = u.MouseX() - gx0, my = u.MouseY() - gy0;
            float nx = (mx - 16.0f) / 228.0f;
            float ny = (124.0f - my) / 108.0f;
            nx = nx < 0.0f ? 0.0f : (nx > 1.0f ? 1.0f : nx);
            ny = ny < 0.0f ? 0.0f : (ny > 1.0f ? 1.0f : ny);
            if (g_ui.bz_drag == 0) {
                rt.settings.SetFloat("bez_x1", nx);
                rt.settings.SetFloat("bez_y1", ny);
            } else {
                rt.settings.SetFloat("bez_x2", nx);
                rt.settings.SetFloat("bez_y2", ny);
            }
        }
        if (deact) {
            g_ui.bz_drag = -1;
            SaveNow(rt);
        }
    }
    f.y = top + h + f.gap;
}

void RowBtnPairCurve(state::Runtime& rt, Ui& u, Flow& f) {
    const float top = f.y;
    const float h = kLineH115 + 10.0f + 2.0f;
    const float bw = (f.w - 6.0f) * 0.5f;
    const bool cubic = GetS(rt, "curve_mode") == "cubic";
    const char* labels[2] = {"Quadratic", "Cubic Bezier"};
    for (int i = 0; i < 2; ++i) {
        const float bx = f.x + i * (bw + 6.0f);
        const bool active = (i == 1) == cubic;
        if (!u.measure) {
            bool hov = false;
            const bool clicked = u.Hit(labels[i], bx, top, bw, h, &hov, nullptr);
            if (clicked) {
                const std::string val = i == 1 ? "cubic" : "quadratic";
                g_ui.pending.push_back([&rt, val] {
                    rt.settings.SetString("curve_mode", val);
                    SaveNow(rt);
                });
            }
            u.Box(bx, top, bx + bw, top + h, C_FIELD_BG, active ? C_ACCENT : C_FIELD_BORDER, 2.0f);
            u.TextLine(bx, top, h, 11.5f, active ? IM_COL32(255, 255, 255, 255) : C_TEXT, labels[i], false, 1, bw);
        }
    }
    f.y = top + h + f.gap;
}

// ---------------------------------------------------------------- tabs
void TabAimbot(state::Runtime& rt, Ui& u, Flow& left, Flow& right) {
    Group(u, left, "Aim Settings", [&](Flow& f) {
        RowCheck(rt, u, f, "aim_en", "Enabled");
        RowKey(rt, u, f, "aim_key", "Activation key");
        RowCheck(rt, u, f, "aim_vis", "Only visible targets");
        RowCheck(rt, u, f, "aim_team", "Team check");
        RowButton(u, f, "Aim Options", [] { g_ui.modal = "aim"; }, "btn_aim_options");
        RowSelect(rt, u, f, "aim_type_sel", "Aim type", {"Normal", "Silent"});
        RowSelect(rt, u, f, "aim_bone_sel", "Target bone", {"Head", "Chest", "Pelvis"});
        RowSelect(rt, u, f, "aim_prio_sel", "Target priority",
                  {"Closest to crosshair", "Closest in distance", "Lowest health"});
        RowSlider(rt, u, f, "aim_fov", "FOV area", 0, 100, "%");
        RowSlider(rt, u, f, "aim_resp", "Response", 1, 10, "");
        RowCheck(rt, u, f, "aim_insta", "Insta bullet");
        RowCheck(rt, u, f, "aim_pred", "Bullet prediction");
        if (GetB(rt, "aim_pred")) {
            Sub(u, f, [&](Flow& sf) {
                RowCheck(rt, u, sf, "aim_pred_drop", "Drop compensation");
                RowSlider(rt, u, sf, "aim_pred_lead", "Prediction lead", 50, 200, "%");
            });
        }
        RowCheck(rt, u, f, "aim_norec", "No recoil");
        if (GetB(rt, "aim_norec")) {
            Sub(u, f, [&](Flow& sf) { RowSlider(rt, u, sf, "norec_pct", "Recoil reduction", 0, 100, " %"); });
        }
        RowCheck(rt, u, f, "aim_nospr", "No spread");
        if (GetB(rt, "aim_nospr")) {
            Sub(u, f, [&](Flow& sf) { RowSlider(rt, u, sf, "nospr_pct", "Spread reduction", 0, 100, " %"); });
        }
    });
    Group(u, left, "Triggerbot", [&](Flow& f) {
        RowCheck(rt, u, f, "trig_en", "Enabled");
        RowSelect(rt, u, f, "trig_mode", nullptr, {"Always On", "Hold Key", "Toggle Key"});
        RowSlider(rt, u, f, "trig_max", "Trigger maximum", 1, 300, " m");
        RowSlider(rt, u, f, "trig_del", "Trigger delay", 0, 1000, " ms");
        RowSelect(rt, u, f, "trig_hb", nullptr, {"Head, Body, Legs", "Head only", "Body only"});
    });

    Group(u, right, "Reticle & Tracers", [&](Flow& f) {
        RowCheck(rt, u, f, "draw_fov", "Draw FOV", SW_VIOLET);
        RowCheck(rt, u, f, "ret_tracers", "Bullet tracers", SW_CYAN);
        if (GetB(rt, "ret_tracers")) {
            Sub(u, f, [&](Flow& sf) { RowSlider(rt, u, sf, "ret_tracer_dur", "Duration", 200, 3000, " ms"); });
        }
    });
    Group(u, right, "Humanization", [&](Flow& f) {
        if (GetI(rt, "aim_type_sel") == 1) {
            if (!u.measure) u.TextLine(f.x, f.y, kLineH115, 11.5f, C_ACCENT, "Silent Aim Humanizer", true);
            f.y += kLineH115 + 6.0f;
            // small gap handled as gap 0 row
            RowSlider(rt, u, f, "sil_hc", "Hitchance", 1, 100, "%");
            RowSlider(rt, u, f, "sil_ms", "Miss spread", 5, 100, "%");
            RowNote(u, f, "100% hits every shot; lower hitchance introduces natural near-misses controlled by miss spread.");
        } else {
            RowCheck(rt, u, f, "hum_en", "Curve Enabled");
            RowBtnPairCurve(rt, u, f);
            RowBezier(rt, u, f);
        }
    });
}

void TabVisuals(state::Runtime& rt, Ui& u, Flow& left, Flow& right) {
    Group(u, left, "Player ESP", [&](Flow& f) {
        RowCheck(rt, u, f, "vis_wall", "Wallhack");
        RowCheck(rt, u, f, "vis_chams", "Chams", SW_CYAN);
        if (GetB(rt, "vis_chams")) {
            Sub(u, f, [&](Flow& sf) {
                RowSelect(rt, u, sf, "vis_chamsstyle", nullptr,
                          {"Occluded + Normal", "Two-Tone Flat", "Visible Only", "Wireframe + Solid"});
                RowSwatch(u, sf, "Visible color", SW_VIOLET);
                RowSwatch(u, sf, "Occluded color", SW_RED);
                RowSlider(rt, u, sf, "vis_chamsalpha", "Chams opacity", 15, 100, "%");
            });
        }
        RowCheck(rt, u, f, "vis_box", "Boxes", SW_VIOLET);
        RowSelect(rt, u, f, "vis_boxstyle", nullptr, {"2D Box", "Corner Box", "3D Box"});
        RowCheck(rt, u, f, "vis_boxfill", "Filled box");
        if (GetB(rt, "vis_boxfill")) {
            Sub(u, f, [&](Flow& sf) {
                RowSwatch(u, sf, "Fill top color", SW_VIOLET);
                RowSlider(rt, u, sf, "vis_bft_op", "Top fill opacity", 0, 100, "%");
                RowSwatch(u, sf, "Fill bottom color", SW_DARK);
                RowSlider(rt, u, sf, "vis_bfb_op", "Bottom fill opacity", 0, 100, "%");
            });
        }
        RowCheck(rt, u, f, "vis_skel", "Skeleton", SW_VIOLET);
        RowCheck(rt, u, f, "vis_head", "Head circle");
        RowSlider(rt, u, f, "vis_skelth", "Skeleton thickness", 10, 40, "");
        RowCheck(rt, u, f, "vis_line", "Snap lines", SW_VIOLET);
        RowSelect(rt, u, f, "vis_snap", nullptr, {"Bottom", "Center", "Top"});
        RowCheck(rt, u, f, "vis_dist", "Distance", SW_LILAC);
        RowCheck(rt, u, f, "vis_hp", "Health / Shield");
        RowCheck(rt, u, f, "vis_wep", "Enemy weapon");
        RowCheck(rt, u, f, "vis_cross", "Crosshair");
        RowCheck(rt, u, f, "vis_tdot", "Target dot");
        RowCheck(rt, u, f, "vis_ktag", "Knocked label");
        RowButton(u, f, "Opacity settings", [] { g_ui.modal = "opacity"; }, "btn_opacity");
    });
    Group(u, right, "Radar", [&](Flow& f) {
        RowCheck(rt, u, f, "rad_en", "Enable radar");
        RowSlider(rt, u, f, "rad_rng", "Maximum distance", 50, 3000, "");
        RowSlider(rt, u, f, "rad_sz", "Radar size", 120, 320, " px");
        RowSelect(rt, u, f, "rad_pos", nullptr, {"Top left", "Top right", "Bottom left", "Bottom right"});
        RowCheck(rt, u, f, "rad_rot", "Rotate with camera");
    });
    Group(u, right, "Screen arrows & Colors", [&](Flow& f) {
        RowCheck(rt, u, f, "arr_en", "Enable arrows");
        RowSlider(rt, u, f, "arr_rng", "Maximum distance", 50, 3000, "");
        RowSlider(rt, u, f, "arr_ins", "Inset from the edge", 0, 100, "%");
        RowCheck(rt, u, f, "vis_col", "Colors by visibility", SW_GREEN);
        RowSwatch(u, f, "Occluded (behind wall)", SW_RED);
        RowCheck(rt, u, f, "vis_kcol", "Knocked color", SW_AMBER);
    });
}

void TabLoot(state::Runtime& rt, Ui& u, Flow& left, Flow& right) {
    Group(u, left, "Loot categories", [&](Flow& f) {
        RowCheck(rt, u, f, "loot_wep", "Weapons");
        RowCheck(rt, u, f, "loot_ammo", "Ammunition");
        RowCheck(rt, u, f, "loot_heal", "Healing & shield");
        RowCheck(rt, u, f, "loot_mat", "Materials");
        RowCheck(rt, u, f, "loot_oth", "Other items");
        RowButton(u, f, "Precise filters", [] { g_ui.modal = "loot"; }, "btn_loot_filters");
    });
    Group(u, left, "World ESP", [&](Flow& f) {
        RowCheck(rt, u, f, "wesp_air", "Supply drops / Airdrops", SW_AMBER);
        RowCheck(rt, u, f, "wesp_veh", "Vehicles", SW_CYAN);
        RowCheck(rt, u, f, "wesp_chest", "Chests / Loot boxes", SW_TEAL);
        RowCheck(rt, u, f, "wesp_dead", "Death boxes", SW_SLATE);
        RowCheck(rt, u, f, "wesp_dist", "Show distance");
        RowCheck(rt, u, f, "wesp_rad", "Show airdrops/vehicles on radar");
    });
    Group(u, right, "Item ESP", [&](Flow& f) {
        RowCheck(rt, u, f, "item_en", "Enable item ESP");
        RowSlider(rt, u, f, "item_rng", "Maximum distance", 25, 3000, "");
        RowSelect(rt, u, f, "item_rar", "Minimum rarity",
                  {"All rarities", "Uncommon and above", "Rare and above", "Epic and above", "Legendary"});
        RowCheck(rt, u, f, "item_dist", "Show distance");
        RowCheck(rt, u, f, "item_bg", "Label background", SW_DARK);
        RowSlider(rt, u, f, "item_op", "Background opacity", 0, 100, "%");
    });
    Group(u, right, "World ESP Ranges", [&](Flow& f) {
        RowSlider(rt, u, f, "wesp_ad_r", "Airdrops max distance", 25, 3000, " m");
        RowSlider(rt, u, f, "wesp_vh_r", "Vehicles max distance", 25, 3000, " m");
        RowSlider(rt, u, f, "wesp_ch_r", "Chests max distance", 25, 3000, " m");
        RowSlider(rt, u, f, "wesp_db_r", "Death boxes max distance", 25, 3000, " m");
    });
}

void TabWorld(state::Runtime& rt, Ui& u, Flow& left, Flow& right) {
    Group(u, left, "Camera & View", [&](Flow& f) {
        RowCheck(rt, u, f, "cam_en", "Enable camera FOV");
        RowSlider(rt, u, f, "cam_fov", "Field of view", 60, 120, " deg");
        RowCheck(rt, u, f, "cam_dist", "Third-person distance");
        RowSlider(rt, u, f, "cam_dist_val", "Camera distance", 20, 250, "");
        RowCheck(rt, u, f, "cam_vrange", "Extend view range");
        RowSlider(rt, u, f, "cam_vrange_pct", "View distance", 100, 300, "%");
    });
    Group(u, left, "Extras", [&](Flow& f) {
        RowCheck(rt, u, f, "tp_en", "Teleport enabled");
        RowKey(rt, u, f, "tp_key", "Teleport key");
        RowCheck(rt, u, f, "wld_wire", "Wireframe world");
    });
    Group(u, right, "Environment & Lighting", [&](Flow& f) {
        RowCheck(rt, u, f, "wld_nofog", "No fog");
        RowCheck(rt, u, f, "wld_nograss", "No grass / foliage");
        RowCheck(rt, u, f, "wld_noshadows", "No shadows");
        RowCheck(rt, u, f, "wld_clear", "Clear weather");
        RowCheck(rt, u, f, "wld_nopost", "Disable post-process");
        RowCheck(rt, u, f, "wld_nosky", "Disable skybox");
        RowCheck(rt, u, f, "wld_bright", "World brightness");
        RowSlider(rt, u, f, "wld_bright_pct", "Brightness", 20, 250, "%");
        RowCheck(rt, u, f, "wld_tint", "Ambient tint", SW_VIOLET);
    });
}

void TabSkins(state::Runtime& rt, Ui& u, Flow& left, Flow& right) {
    Group(u, left, "Skin Changer", [&](Flow& f) {
        RowCheck(rt, u, f, "skin_en", "Enable Skin Changer");
        RowNote(u, f, "Ready: catalog synced - permanent variants prioritized");
        RowSwatch(u, f, "Active character slots", -1, true);
        RowNote(u, f, "Select a suit, accessory or weapon finish on the right. Restores your last equipped locker skin when cleared.");
        RowButton(u, f, "Clear all skins",
                  [] { Toast("Skin Changer", "Cleared custom slots - Locker restored"); }, "btn_clear_skins");
    });
    Group(u, right, "Skin Catalog", [&](Flow& f) {
        RowSelect(rt, u, f, "skin_cat", nullptr, {"Suits", "Weapons", "Hair & Head", "Back & Wings", "Parachute"});
        static const char* const kSkins[] = {"[Suit M] Shadow Tactical", "[Suit F] Frostline Operator",
                                             "[Suit M] Steel Dragon", "[Suit F] Starlight Sentinel",
                                             "[Suit M] Abyssal Warden", "[Suit F] Winter Valkyrie"};
        for (int i = 0; i < 6; ++i) {
            const float top = f.y;
            const float h = kLineH11 + 12.0f + 2.0f;  // padding 6+6 + border 2 + line
            if (!u.measure) {
                u.Box(f.x, top, f.x + f.w, top + h, IM_COL32(10, 18, 32, 255), IM_COL32(27, 42, 66, 255), 3.0f);
                u.TextLine(f.x + 9.0f, top, h, 11.0f, IM_COL32(219, 234, 254, 255), kSkins[i], false);
                const float bw = u.TextW(11.0f, "Equip") + 16.0f + 2.0f;
                const float bx = f.x + f.w - 9.0f - bw, by = top + (h - 23.05f) * 0.5f;
                char id[32];
                std::snprintf(id, sizeof(id), "equip_%d", i);
                bool hov = false;
                const bool clicked = u.Hit(id, bx, by, bw, 23.05f, &hov, nullptr);
                if (clicked) {
                    const std::string t = std::string("Skin applied|") + kSkins[i];
                    Toast("Skin applied", kSkins[i]);
                }
                u.Box(bx, by, bx + bw, by + 23.05f, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
                u.TextLine(bx, by, 23.05f, 11.0f, C_BRIGHT, "Equip", false, 1, bw);
            }
            f.y = top + h + 6.0f;
        }
    });
}

void TabMisc(state::Runtime& rt, Ui& u, Flow& left, Flow& right) {
    Group(u, left, "Feature hotkeys", [&](Flow& f) {
        static const char* const kHk[][2] = {
            {"Aimbot", "hk_aimbot"}, {"Silent aim", "hk_silent"}, {"Insta bullet", "hk_insta"},
            {"No recoil", "hk_norec"}, {"No spread", "hk_nospr"}, {"Team check", "hk_team"},
            {"Wallhack", "hk_wall"}, {"Chams", "hk_chams"}, {"Skeleton", "hk_skel"},
            {"Snap lines", "hk_line"}, {"Boxes", "hk_box"}, {"Distance", "hk_dist"},
            {"Health / Shield", "hk_hp"}, {"Crosshair", "hk_cross"}, {"Draw FOV", "hk_fov"},
            {"Radar", "hk_radar"}, {"Item ESP", "hk_item"}, {"Camera FOV", "hk_cam"},
            {"Teleport enabled", "hk_tp"}, {"Offscreen arrows", "hk_arrows"}, {"Enemy weapon", "hk_wep"},
            {"Triggerbot", "hk_trig"}, {"Spinbot", "hk_spin"}};
        const float view_h = 290.0f;
        const float top = f.y;
        const float view_x0 = u.ox + f.x * u.sc, view_y0 = u.oy + top * u.sc;
        if (!u.measure) {
            // scroll clip region
            const float wheel = ImGui::GetIO().MouseWheel;
            const float vw = f.w * u.sc, vh = view_h * u.sc;
            const bool hov = ImGui::IsMouseHoveringRect(ImVec2(view_x0, view_y0), ImVec2(view_x0 + vw, view_y0 + vh));
            if (hov && wheel != 0.0f) g_ui.hk_scroll -= wheel * 36.0f;
        }
        // measure total height of the rows
        const float row_h = kLineH11 + 4.0f + 2.0f + 6.0f;
        const float total = static_cast<float>(sizeof(kHk) / sizeof(kHk[0])) * row_h - 6.0f;
        const float max_scroll = std::max(0.0f, total - view_h);
        if (g_ui.hk_scroll > max_scroll) g_ui.hk_scroll = max_scroll;
        if (g_ui.hk_scroll < 0.0f) g_ui.hk_scroll = 0.0f;
        if (!u.measure) {
            ImGui::PushClipRect(ImVec2(view_x0, view_y0), ImVec2(view_x0 + f.w * u.sc, view_y0 + view_h * u.sc), true);
            Flow sf{u, f.x, top - g_ui.hk_scroll, f.w};
            for (const auto& hk : kHk) RowKey(rt, u, sf, hk[1], hk[0]);
            ImGui::PopClipRect();
        }
        f.y = top + view_h + f.gap;
    });
    Group(u, right, "Stream & Privacy", [&](Flow& f) {
        RowCheck(rt, u, f, "stream_en", "Stream proof (session)");
        RowNote(u, f, "Hide the menu and visual aids from capture.");
        RowCheck(rt, u, f, "priv_mos", "Privacy mosaic covers");
        RowButton(u, f, "Privacy zones", [] { g_ui.modal = "privacy"; }, "btn_privacy");
        RowButton(u, f, "Test notification",
                  [] { Toast("Hotkey preview", "Press Esc/Del or x to unbind"); }, "btn_test_notif");
    });
    Group(u, right, "Movement & Extras", [&](Flow& f) {
        RowCheck(rt, u, f, "spin_en", "Spinbot");
        RowSlider(rt, u, f, "spin_spd", "Rotation speed", 30, 1440, " deg/s");
    });
}

void TabSettings(state::Runtime& rt, Ui& u, Flow& col) {
    Group(u, col, "Overlay & Menu controls", [&](Flow& f) {
        RowKey(rt, u, f, "set_menu_key", "Show / hide");
        RowSelect(rt, u, f, "set_notif_pos", "Notification position",
                  {"Top left", "Top right", "Bottom left", "Bottom right"});
        RowCheck(rt, u, f, "hud_minihud", "Mini HUD / Watermark");
        RowButtonInline(u, f, {{"Center menu", [] {}},
                               {"Compact size", [] {}}});
    });
    Group(u, col, "Cloud presets & Config", [&](Flow& f) {
        RowButtonInline(u, f,
                        {{"Save config",
                          [&] {
                              if (!rt.settings_path.empty()) config::SaveFile(rt.settings, rt.settings_path);
                              rt.settings.ClearDirty();
                          }},
                         {"Named presets", [] { g_ui.modal = "presets"; }},
                         {"Share configuration", [] { g_ui.modal = "share"; }},
                         {"Reset all settings",
                          [&] {
                              g_ui.pending.push_back([&rt] {
                                  rt.settings.ResetToDefaults();
                                  SaveNow(rt);
                              });
                              Toast("Settings reset", "Defaults restored for demo");
                          }}});
        RowNote(u, f, rt.settings.Dirty() ? "Unsaved changes" : "All changes saved");
    });
}

// ---------------------------------------------------------------- modals
void RowSliderInt(state::Runtime& rt, Ui& u, Flow& f, const char* key, const char* label, int mn, int mx,
                  const char* unit) {
    RowSlider(rt, u, f, key, label, static_cast<float>(mn), static_cast<float>(mx), unit);
}

void DrawModalContent(state::Runtime& rt, Ui& u, Flow& f) {
    const std::string& m = g_ui.modal;
    if (m == "aim") {
        Group(u, f, "Selection area", [&](Flow& cf) {
            RowCheck(rt, u, cf, "ao_corners", "Reach screen corners");
            RowSlider(rt, u, cf, "ao_dist", "Maximum distance", 0, 500, " m");
            RowCheck(rt, u, cf, "ao_marker", "Selected target marker");
            RowCheck(rt, u, cf, "ao_knocked", "Ignore knocked / downed");
            RowCheck(rt, u, cf, "ao_dynfov", "Dynamic FOV");
            RowCheck(rt, u, cf, "ao_sticky", "Sticky target lock");
            RowSlider(rt, u, cf, "ao_swdelay", "Target switch delay", 0, 1000, " ms");
            RowSlider(rt, u, cf, "ao_dead", "Aim deadzone", 0, 25, " px");
        });
        Group(u, f, "Bone selection", [&](Flow& cf) {
            RowCheck(rt, u, cf, "ao_autobone", "Auto bone");
            RowSelect(rt, u, cf, "ao_bz", "Body zones", {"Head and torso", "Full body", "With hands and feet"});
            RowSelect(rt, u, cf, "ao_bp", "Bone priority", {"Primary first", "Upper body first", "Closest to crosshair"});
            RowSlider(rt, u, cf, "ao_stab", "Keep visible bone", 0, 500, " ms");
            RowCheck(rt, u, cf, "ao_fallback", "Use visible alternative");
            RowSelect(rt, u, cf, "ao_alt", "Alternative bone", {"Head", "Chest", "Pelvis"});
        });
    } else if (m == "opacity") {
        Group(u, f, "Player & world", [&](Flow& cf) {
            RowSlider(rt, u, cf, "op_master", "All marks", 0, 100, "%");
            RowSlider(rt, u, cf, "op_skel", "Skeleton", 0, 100, "%");
            RowSlider(rt, u, cf, "op_box", "Boxes", 0, 100, "%");
            RowSlider(rt, u, cf, "op_txt", "Text and health", 0, 100, "%");
            RowSlider(rt, u, cf, "op_snap", "Snap lines", 0, 100, "%");
        });
        Group(u, f, "Extras & HUD", [&](Flow& cf) {
            RowSlider(rt, u, cf, "op_rad", "Radar and arrows", 0, 100, "%");
            RowSlider(rt, u, cf, "op_item", "Items", 0, 100, "%");
            RowSlider(rt, u, cf, "op_ret", "FOV, crosshair and target", 0, 100, "%");
        });
    } else if (m == "loot") {
        Group(u, f, "Weapons", [&](Flow& cf) {
            RowCheck(rt, u, cf, "lt_scar", "SCAR");
            RowCheck(rt, u, cf, "lt_ak", "AK-47");
            RowCheck(rt, u, cf, "lt_s1897", "S1897");
            RowCheck(rt, u, cf, "lt_awm", "Barrett / AWM");
        });
        Group(u, f, "Healing & utilities", [&](Flow& cf) {
            RowCheck(rt, u, cf, "lt_med", "Medkit");
            RowCheck(rt, u, cf, "lt_shield", "Shield Potion");
            RowCheck(rt, u, cf, "lt_mini", "Mini Shield");
            RowCheck(rt, u, cf, "lt_mat", "Rare Materials");
        });
    } else if (m == "privacy") {
        Group(u, f, "Active mosaic covers", [&](Flow& cf) {
            RowCheck(rt, u, cf, "pz_lobby", "Mask lobby party code");
            RowCheck(rt, u, cf, "pz_name", "Mask local nickname");
            RowSlider(rt, u, cf, "pz_blur", "Mosaic intensity", 10, 100, "%");
        });
    } else if (m == "profiles") {
        static const char* const kProf[3] = {"General (Default profile)", "SCAR (Rifle - Smooth 4 - FOV 28%)",
                                             "S1897 (Shotgun - Silent - FOV 45%)"};
        Group(u, f, "Saved weapon setups", [&](Flow& cf) {
            for (int i = 0; i < 3; ++i) {
                RowCheck(rt, u, cf, i == 0 ? "prof_gen" : (i == 1 ? "prof_scar" : "prof_shot"), kProf[i]);
            }
        });
    } else if (m == "presets") {
        Group(u, f, "Your presets (3 / 20 saved)", [&](Flow& cf) {
            static const char* const kNames[3] = {"Legit Balanced (Revive & Nova)", "Arena Private + Triggerbot",
                                                  "Visuals Clean (Stream Proof)"};
            for (int i = 0; i < 3; ++i) {
                const float top = cf.y;
                const float h = kLineH115 + 10.0f + 2.0f;
                if (!u.measure) {
                    u.TextLine(cf.x, top, h, 11.5f, C_TEXT, kNames[i], false);
                    const float bw = 82.0f, bx = cf.x + cf.w - bw;
                    char id[32];
                    std::snprintf(id, sizeof(id), "load_preset_%d", i);
                    bool hov = false;
                    if (u.Hit(id, bx, top, bw, h, &hov, nullptr)) Toast("Preset loaded", kNames[i]);
                    u.Box(bx, top, bx + bw, top + h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
                    u.TextLine(bx, top, h, 11.5f, C_TEXT, "Load preset", false, 1, bw);
                }
                cf.y = top + h + 6.0f;
            }
        });
    } else if (m == "share") {
        Group(u, f, "Cloud share code", [&](Flow& cf) {
            RowNote(u, cf, "Share weapon profiles, visuals and hotkeys between CD Revive and CD Nova.");
            const float top = cf.y;
            const float h = kLineH115 + 10.0f + 2.0f;
            if (!u.measure) {
                u.Box(cf.x, top, cf.x + 180.0f, top + h, C_BEZIER_BG, C_FIELD_BORDER, 2.0f);
                u.TextLine(cf.x, top, h, 12.0f, C_ACCENT, "KRYON-4F9A-82C1", false, 1, 180.0f);
                const float bw = 120.0f, bx = cf.x + cf.w - bw;
                bool hov = false;
                if (u.Hit("gen_share", bx, top, bw, h, &hov, nullptr)) {
                    Toast("Share code ready", "KRYON-4F9A-82C1 generated");
                }
                u.Box(bx, top, bx + bw, top + h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
                u.TextLine(bx, top, h, 11.5f, C_TEXT, "Generate code", false, 1, bw);
            }
            cf.y = top + h + 6.0f;
        });
    }
}

const char* ModalTitle(const std::string& m) {
    if (m == "aim") return "Aim options  -  Editing: General";
    if (m == "opacity") return "Opacity settings";
    if (m == "loot") return "Precise loot filters";
    if (m == "privacy") return "Privacy zones";
    if (m == "profiles") return "Weapon Profiles (3 / 20)";
    if (m == "presets") return "Cloud presets";
    if (m == "share") return "Share configuration";
    return "";
}

// ---------------------------------------------------------------- menu frame
void DrawTitlebar(state::Runtime& rt, Ui& u, float local_y) {
    (void)rt;
    const float line_top = local_y;
    const float line_h = kLineH13;  // 20.15
    const float lx = 14.0f, ly = line_top + (line_h - 16.0f) * 0.5f;
    if (!u.measure) {
        // vector logo (K + santa hat from /assets/logo.svg, viewBox 0 -6 66 70 mapped into 16x16)
        ImDrawList* dl = u.dl;
        auto P = [&](float x, float y) {
            return ImVec2(u.ox + (lx + x * 16.0f / 66.0f) * u.sc, u.oy + (ly + (y + 6.0f) * 16.0f / 70.0f) * u.sc);
        };
        ImVec2 stem[] = {P(18, 12), P(31, 12), P(26, 31), P(22, 41), P(17, 60), P(3, 60)};
        ImVec2 armU[] = {P(26, 31), P(46, 12), P(62, 12), P(36, 37), P(22, 41)};
        ImVec2 armL[] = {P(36, 37), P(50, 60), P(34, 60), P(22, 41)};
        dl->AddConvexPolyFilled(stem, 6, IM_COL32(214, 232, 255, 255));
        dl->AddConvexPolyFilled(armU, 5, IM_COL32(240, 248, 255, 255));
        dl->AddConvexPolyFilled(armL, 4, IM_COL32(147, 197, 253, 255));
        // santa hat (rotated -14 deg around (24,14))
        const float ang = -14.0f * 3.14159265f / 180.0f;
        auto rot = [&](float x, float y, float& ox2, float& oy2) {
            const float dx = x - 24.0f, dy = y - 14.0f;
            ox2 = 24.0f + dx * std::cos(ang) - dy * std::sin(ang);
            oy2 = 14.0f + dx * std::sin(ang) + dy * std::cos(ang);
        };
        auto RP = [&](float x, float y) {
            float rx, ry;
            rot(x, y, rx, ry);
            return P(rx, ry);
        };
        ImVec2 hat[] = {RP(13, 13), RP(15, 6), RP(21, 1), RP(29, -1), RP(37, 2), RP(43, 6),
                        RP(45, 9), RP(44, 11), RP(39, 8), RP(34, 7), RP(32, 13)};
        dl->AddConvexPolyFilled(hat, 11, IM_COL32(225, 29, 72, 255));
        ImVec2 fur[] = {RP(10, 10), RP(35, 10), RP(35, 16.8f), RP(10, 16.8f)};
        dl->AddConvexPolyFilled(fur, 4, IM_COL32(248, 250, 252, 255));
        const ImVec2 pom = RP(44.5f, 9.5f);
        dl->AddCircleFilled(pom, 4.3f * 16.0f / 66.0f * u.sc, IM_COL32(248, 250, 252, 255), 12);

        const float bx = lx + 16.0f + 7.0f;
        u.TextLine(bx, line_top, line_h, 13.0f, C_BRIGHT, "kryon.", true);
        const float w1 = u.TextW(13.0f, "kryon.", true);
        u.TextLine(bx + w1 + 7.0f, line_top, line_h, 11.5f, C_ACCENT, "best", true);

        // right cluster: License active | Demo [ - ][ x ]
        const float right = 846.0f;
        const float wLic = u.TextW(11.5f, "License active", true);
        const float wDemo = u.TextW(11.5f, "| Demo", false);
        const float wBtn = 18.0f, gapBtn = 3.0f;
        const float btn2x = right - wBtn;
        const float btn1x = btn2x - gapBtn - wBtn;
        const float demoRight = btn1x - 14.0f;  // gap 8 + margin-left 6
        const float demoX = demoRight - wDemo;
        const float licX = demoX - 8.0f - wLic;
        u.TextLine(licX, line_top, line_h, 11.5f, C_GREEN, "License active", true);
        u.TextLine(demoX, line_top, line_h, 11.5f, C_MUTED, "| Demo", false);
        const float by = line_top + (line_h - 18.0f) * 0.5f;
        u.Box(btn1x, by, btn1x + wBtn, by + 18.0f, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        u.Box(btn2x, by, btn2x + wBtn, by + 18.0f, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        u.TextLine(btn1x, by, 18.0f, 10.0f, C_SWATCH[SW_SLATE], "-", false, 1, wBtn);
        u.TextLine(btn2x, by, 18.0f, 10.0f, C_SWATCH[SW_SLATE], "x", false, 1, wBtn);
    }
}

struct TabLayout {
    float inner_bottom = 0.0f;  // local boundary
    float height = 0.0f;        // total window height
};

TabLayout LayoutAll(state::Runtime& rt, Ui& u, bool measure) {
    u.measure = measure;
    TabLayout out;
    // title bar
    DrawTitlebar(rt, u, 12.0f);
    const float inner_top = 40.0f;
    const float content_x = 25.0f, content_w = 810.0f;
    const float tabs_top = inner_top + 11.0f;  // 51
    const float tabs_h = 27.0f;
    const float border_y = tabs_top + tabs_h;  // 78
    const float body_top = border_y + 1.0f + 10.0f;  // 89

    // ---- tabs header
    static const char* const kTabs[7] = {"Aimbot", "Visuals", "Loot & World", "World", "Skins", "Misc", "Settings"};
    {
        float tx = content_x;
        for (int i = 0; i < 7; ++i) {
            const float tw = u.TextW(11.5f, kTabs[i]) + 24.0f + 2.0f;
            const bool active = rt.menu_tab == i;
            if (!measure) {
                const float y0 = tabs_top, y1 = border_y;
                u.Rect(tx, y0, tx + tw, y1, active ? C_GROUP_BG : C_WIN_BG);
                u.Rect(tx, y0, tx + tw, y0 + 1.0f, C_INNER_BORDER);
                u.Rect(tx, y0, tx + 1.0f, y1, C_INNER_BORDER);
                u.Rect(tx + tw - 1.0f, y0, tx + tw, y1, C_INNER_BORDER);
                if (active) u.Rect(tx + 1.0f, y0 + 1.0f, tx + tw - 1.0f, y0 + 3.0f, C_ACCENT);
                u.TextLine(tx + 1.0f + 12.0f, y0, tabs_h, 11.5f, active ? C_BRIGHT : C_MUTED, kTabs[i], false);
                bool hov = false;
                const bool clicked = u.Hit(kTabs[i], tx, y0, tw, tabs_h, &hov, nullptr);
                if (clicked) {
                    g_ui.pending.push_back([&rt, i] { rt.menu_tab = i; });
                }
            }
            tx += tw;
        }
        if (!measure) u.Rect(content_x, border_y, content_x + content_w, border_y + 1.0f, C_INNER_BORDER);
    }

    // ---- profile bar
    {
        const float y = body_top;
        const float h = 25.0f;
        if (!measure) {
            const float lw = u.TextW(11.5f, "Profile:");
            u.TextLine(content_x, y, h, 11.5f, C_MUTED, "Profile:", false);
            const float selx = std::floor(content_x + lw + 8.0f + 0.5f);
            const float selw = 79.0f;
            bool hov = false;
            if (u.Hit("profile_sel", selx, y, selw, h, &hov, nullptr)) {
                g_ui.combo_key = "aim_profile";
                g_ui.combo_opts = {"General", "SCAR", "S1897"};
                g_ui.combo_cur = std::clamp(GetI(rt, "aim_profile"), 0, 2);
                g_ui.combo_x = u.ox + selx * u.sc;
                g_ui.combo_y = u.oy + (y + h + 2.0f) * u.sc;
                g_ui.combo_w = selw * u.sc;
                g_ui.combo_sc = u.sc;
            }
            u.Box(selx, y, selx + selw, y + h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
            const int pi = std::clamp(GetI(rt, "aim_profile"), 0, 2);
            static const char* const kProf[3] = {"General", "SCAR", "S1897"};
            u.TextLine(selx + 9.0f, y, h, 11.5f, C_BRIGHT, kProf[pi], false);
            const float acx = selx + selw - 12.0f, acy = y + h * 0.5f + 0.5f;
            u.Line(acx - 4.0f, acy - 2.0f, acx, acy + 2.2f, C_TEXT, 1.5f);
            u.Line(acx, acy + 2.2f, acx + 4.0f, acy - 2.0f, C_TEXT, 1.5f);

            const float mbx = std::floor(selx + selw + 8.0f + 0.5f);
            const float mbw = std::floor(u.TextW(11.0f, "Manage profiles") + 16.0f + 1.0f);
            if (u.Hit("manage_profiles", mbx, y, mbw, h, &hov, nullptr)) g_ui.modal = "profiles";
            u.Box(mbx, y, mbx + mbw, y + h, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
            u.TextLine(mbx, y, h, 11.0f, C_BRIGHT, "Manage profiles", false, 1, mbw);

            const float cbx = std::floor(mbx + mbw + 8.0f + 0.5f);
            const float cby = std::floor(y + (h - 13.0f) * 0.5f + 0.5f);
            if (u.Hit("auto_switch", cbx, y, 13.0f + 7.0f + u.TextW(11.5f, "Auto switch"), h, &hov, nullptr)) {
                g_ui.pending.push_back([&rt] {
                    rt.settings.SetBool("aim_auto_switch", !rt.settings.GetBool("aim_auto_switch"));
                    SaveNow(rt);
                });
            }
            const bool as = GetB(rt, "aim_auto_switch");
            u.Box(cbx, cby, cbx + 13.0f, cby + 13.0f, as ? C_ACCENT : C_FIELD_BG, as ? C_ACCENT : C_BOX_BORDER, 2.0f);
            if (as) {
                const float px = cbx + 3.4f, py = cby + 7.2f, S = u.sc;
                u.dl->AddLine(ImVec2(u.ox + px * S, u.oy + py * S), ImVec2(u.ox + (px + 2.5f) * S, u.oy + (py + 2.6f) * S), C_CHECK, 1.8f * S);
                u.dl->AddLine(ImVec2(u.ox + (px + 2.5f) * S, u.oy + (py + 2.6f) * S), ImVec2(u.ox + (px + 6.8f) * S, u.oy + (py - 2.4f) * S), C_CHECK, 1.8f * S);
            }
            u.TextLine(cbx + 20.0f, y, h, 11.5f, C_TEXT, "Auto switch", false);

            static const char* const kProf2[3] = {"General", "SCAR", "S1897"};
            const std::string edit = std::string("Editing: ") + kProf2[pi];
            u.TextLine(content_x, y, h, 11.5f, C_ACCENT, edit.c_str(), true, 2, content_w);
        }
        if (!measure) u.Rect(content_x, body_top + h + 8.0f, content_x + content_w, body_top + h + 9.0f, C_PROFILE_LINE);
    }

    // ---- columns
    const float cols_top = body_top + 25.0f + 9.0f + 10.0f;  // 133
    float col_bottom = cols_top;
    {
        Flow left{u, content_x, cols_top, 400.0f};
        Flow right{u, content_x + 410.0f, cols_top, 400.0f};
        switch (rt.menu_tab) {
            case 0: TabAimbot(rt, u, left, right); break;
            case 1: TabVisuals(rt, u, left, right); break;
            case 2: TabLoot(rt, u, left, right); break;
            case 3: TabWorld(rt, u, left, right); break;
            case 4: TabSkins(rt, u, left, right); break;
            case 5: TabMisc(rt, u, left, right); break;
            default: TabSettings(rt, u, left); right.y = cols_top; break;
        }
        const float lb = left.y > cols_top + 1.0f ? left.y - 10.0f : cols_top;
        const float rb = right.y > cols_top + 1.0f ? right.y - 10.0f : cols_top;
        col_bottom = std::max(lb, rb);
    }
    out.inner_bottom = std::round(col_bottom + 11.0f);
    out.height = out.inner_bottom + 8.0f + 28.0f + 9.0f + 1.0f;

    return out;
}

}  // namespace

// The drawing order issue above is handled in DrawKryon: we run LayoutAll in measure mode first to get the
// height, paint the window / inner backgrounds, then run the layout again in draw mode.

void RegisterKryonDefaults(Store& s) {
    s.AddDefaults({
        // aimbot
        {"aim_en", Value::Bool(true)}, {"aim_key", Value::String("m2")}, {"aim_vis", Value::Bool(false)},
        {"aim_team", Value::Bool(true)}, {"aim_type_sel", Value::Int(0)}, {"aim_bone_sel", Value::Int(0)},
        {"aim_prio_sel", Value::Int(0)}, {"aim_fov", Value::Float(30.0f)}, {"aim_resp", Value::Float(4.0f)},
        {"aim_insta", Value::Bool(false)}, {"aim_pred", Value::Bool(false)}, {"aim_pred_drop", Value::Bool(true)},
        {"aim_pred_lead", Value::Float(100.0f)}, {"aim_norec", Value::Bool(true)}, {"norec_pct", Value::Float(100.0f)},
        {"aim_nospr", Value::Bool(false)}, {"nospr_pct", Value::Float(100.0f)},
        {"aim_auto_switch", Value::Bool(true)}, {"aim_profile", Value::Int(0)},
        {"curve_mode", Value::String("quadratic")}, {"bez_x1", Value::Float(0.35f)}, {"bez_y1", Value::Float(0.76f)},
        {"bez_x2", Value::Float(0.68f)}, {"bez_y2", Value::Float(0.89f)}, {"hum_en", Value::Bool(true)},
        {"sil_hc", Value::Float(100.0f)}, {"sil_ms", Value::Float(25.0f)},
        {"trig_en", Value::Bool(false)}, {"trig_mode", Value::Int(0)}, {"trig_max", Value::Float(120.0f)},
        {"trig_del", Value::Float(45.0f)}, {"trig_hb", Value::Int(0)},
        {"draw_fov", Value::Bool(true)}, {"ret_tracers", Value::Bool(false)}, {"ret_tracer_dur", Value::Float(1000.0f)},
        // aim modal
        {"ao_corners", Value::Bool(false)}, {"ao_dist", Value::Float(0.0f)}, {"ao_marker", Value::Bool(true)},
        {"ao_knocked", Value::Bool(true)}, {"ao_dynfov", Value::Bool(false)}, {"ao_sticky", Value::Bool(false)},
        {"ao_swdelay", Value::Float(120.0f)}, {"ao_dead", Value::Float(2.0f)}, {"ao_autobone", Value::Bool(true)},
        {"ao_bz", Value::Int(0)}, {"ao_bp", Value::Int(0)}, {"ao_stab", Value::Float(180.0f)},
        {"ao_fallback", Value::Bool(true)}, {"ao_alt", Value::Int(0)},
        // visuals
        {"vis_wall", Value::Bool(false)}, {"vis_chams", Value::Bool(true)}, {"vis_chamsstyle", Value::Int(0)},
        {"vis_chamsalpha", Value::Float(85.0f)}, {"vis_box", Value::Bool(true)}, {"vis_boxstyle", Value::Int(0)},
        {"vis_boxfill", Value::Bool(false)}, {"vis_bft_op", Value::Float(40.0f)}, {"vis_bfb_op", Value::Float(5.0f)},
        {"vis_skel", Value::Bool(true)}, {"vis_head", Value::Bool(false)}, {"vis_skelth", Value::Float(15.0f)},
        {"vis_line", Value::Bool(true)}, {"vis_snap", Value::Int(0)}, {"vis_dist", Value::Bool(false)},
        {"vis_hp", Value::Bool(true)}, {"vis_wep", Value::Bool(false)}, {"vis_cross", Value::Bool(false)},
        {"vis_tdot", Value::Bool(false)}, {"vis_ktag", Value::Bool(true)},
        {"rad_en", Value::Bool(false)}, {"rad_rng", Value::Float(150.0f)}, {"rad_sz", Value::Float(200.0f)},
        {"rad_pos", Value::Int(0)}, {"rad_rot", Value::Bool(false)},
        {"arr_en", Value::Bool(true)}, {"arr_rng", Value::Float(3000.0f)}, {"arr_ins", Value::Float(45.0f)},
        {"vis_col", Value::Bool(true)}, {"vis_kcol", Value::Bool(true)},
        // opacity modal
        {"op_master", Value::Float(100.0f)}, {"op_skel", Value::Float(100.0f)}, {"op_box", Value::Float(100.0f)},
        {"op_txt", Value::Float(100.0f)}, {"op_snap", Value::Float(90.0f)}, {"op_rad", Value::Float(95.0f)},
        {"op_item", Value::Float(100.0f)}, {"op_ret", Value::Float(85.0f)},
        // loot
        {"loot_wep", Value::Bool(true)}, {"loot_ammo", Value::Bool(false)}, {"loot_heal", Value::Bool(true)},
        {"loot_mat", Value::Bool(false)}, {"loot_oth", Value::Bool(false)},
        {"wesp_air", Value::Bool(true)}, {"wesp_veh", Value::Bool(true)}, {"wesp_chest", Value::Bool(false)},
        {"wesp_dead", Value::Bool(false)}, {"wesp_dist", Value::Bool(true)}, {"wesp_rad", Value::Bool(true)},
        {"item_en", Value::Bool(true)}, {"item_rng", Value::Float(250.0f)}, {"item_rar", Value::Int(0)},
        {"item_dist", Value::Bool(true)}, {"item_bg", Value::Bool(true)}, {"item_op", Value::Float(70.0f)},
        {"wesp_ad_r", Value::Float(500.0f)}, {"wesp_vh_r", Value::Float(500.0f)}, {"wesp_ch_r", Value::Float(250.0f)},
        {"wesp_db_r", Value::Float(300.0f)},
        {"lt_scar", Value::Bool(true)}, {"lt_ak", Value::Bool(true)}, {"lt_s1897", Value::Bool(true)},
        {"lt_awm", Value::Bool(true)}, {"lt_med", Value::Bool(true)}, {"lt_shield", Value::Bool(true)},
        {"lt_mini", Value::Bool(false)}, {"lt_mat", Value::Bool(false)},
        // world
        {"cam_en", Value::Bool(false)}, {"cam_fov", Value::Float(90.0f)}, {"cam_dist", Value::Bool(false)},
        {"cam_dist_val", Value::Float(75.0f)}, {"cam_vrange", Value::Bool(false)},
        {"cam_vrange_pct", Value::Float(150.0f)}, {"tp_en", Value::Bool(false)}, {"tp_key", Value::String("V")},
        {"wld_wire", Value::Bool(false)}, {"wld_nofog", Value::Bool(false)}, {"wld_nograss", Value::Bool(false)},
        {"wld_noshadows", Value::Bool(false)}, {"wld_clear", Value::Bool(false)}, {"wld_nopost", Value::Bool(false)},
        {"wld_nosky", Value::Bool(false)}, {"wld_bright", Value::Bool(false)}, {"wld_bright_pct", Value::Float(100.0f)},
        {"wld_tint", Value::Bool(false)},
        // skins
        {"skin_en", Value::Bool(true)}, {"skin_cat", Value::Int(0)},
        // misc
        {"hk_aimbot", Value::String("F1")}, {"hk_silent", Value::String("---")}, {"hk_insta", Value::String("---")},
        {"hk_norec", Value::String("---")}, {"hk_nospr", Value::String("---")}, {"hk_team", Value::String("---")},
        {"hk_wall", Value::String("F2")}, {"hk_chams", Value::String("---")}, {"hk_skel", Value::String("F3")},
        {"hk_line", Value::String("---")}, {"hk_box", Value::String("F4")}, {"hk_dist", Value::String("---")},
        {"hk_hp", Value::String("---")}, {"hk_cross", Value::String("---")}, {"hk_fov", Value::String("---")},
        {"hk_radar", Value::String("F5")}, {"hk_item", Value::String("F7")}, {"hk_cam", Value::String("---")},
        {"hk_tp", Value::String("V")}, {"hk_arrows", Value::String("---")}, {"hk_wep", Value::String("---")},
        {"hk_trig", Value::String("m4")}, {"hk_spin", Value::String("F8")},
        {"stream_en", Value::Bool(true)}, {"priv_mos", Value::Bool(false)}, {"spin_en", Value::Bool(false)},
        {"spin_spd", Value::Float(360.0f)},
        {"pz_lobby", Value::Bool(true)}, {"pz_name", Value::Bool(true)}, {"pz_blur", Value::Float(80.0f)},
        // settings
        {"set_menu_key", Value::String("J")}, {"set_notif_pos", Value::Int(0)}, {"hud_minihud", Value::Bool(true)},
        {"prof_gen", Value::Bool(true)}, {"prof_scar", Value::Bool(true)}, {"prof_shot", Value::Bool(true)},
    });
}

void EnsureFonts() {
    if (g_fonts_ready) return;
    ImGuiIO& io = ImGui::GetIO();
    auto add = [&](float size) -> ImFont* {
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        cfg.OversampleH = 1;
        cfg.OversampleV = 1;
        cfg.RasterizerDensity = 2.0f;
        cfg.GlyphOffset = ImVec2(0.0f, 0.0f);
        return io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(font_data::kIbmPlexSans),
                                              static_cast<int>(font_data::kIbmPlexSansSize), size, &cfg);
    };
    g_f11 = add(11.0f * kEm);
    g_f115 = add(11.5f * kEm);
    g_f12 = add(12.0f * kEm);
    g_f13 = add(13.0f * kEm);
    g_fonts_ready = true;
}

void FeedMouse() {
    ImGuiIO& io = ImGui::GetIO();
    static HWND game = nullptr;
    if (!game || !IsWindow(game)) {
        HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        if (pid == GetCurrentProcessId()) game = fg;
    }
    if (game) {
        POINT p{};
        GetCursorPos(&p);
        ScreenToClient(game, &p);
        io.AddMousePosEvent(static_cast<float>(p.x), static_cast<float>(p.y));
    }
    io.AddMouseButtonEvent(0, (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
    io.AddMouseButtonEvent(1, (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
    io.AddMouseButtonEvent(2, (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0);
    io.MouseDrawCursor = true;
}

namespace {

void PollCapture(state::Runtime& rt) {
    if (g_ui.capture_key.empty()) return;
    const std::string& key = g_ui.capture_key;
    bool any = false;
    for (int vk = 1; vk < 0xFF; ++vk) {
        if (vk == VK_ESCAPE || vk == VK_BACK || vk == VK_DELETE) continue;
        if (GetAsyncKeyState(vk) & 0x8000) {
            any = true;
            if (g_ui.capture_armed) {
                rt.settings.SetString(key, VkShort(vk));
                if (key == "set_menu_key") rt.settings.SetInt("menu_key", vk, false);
                SaveNow(rt);
                g_ui.capture_key.clear();
                g_ui.capture_armed = false;
                return;
            }
        }
    }
    if (g_ui.capture_armed && ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) || (GetAsyncKeyState(VK_DELETE) & 0x8000) ||
                               (GetAsyncKeyState(VK_BACK) & 0x8000))) {
        rt.settings.SetString(key, "---");
        SaveNow(rt);
        g_ui.capture_key.clear();
        g_ui.capture_armed = false;
        return;
    }
    if (!any) g_ui.capture_armed = true;
}

void DrawComboPopup(state::Runtime& rt) {
    if (g_ui.combo_key.empty()) return;
    const int n = static_cast<int>(g_ui.combo_opts.size());
    const float sc = g_ui.combo_sc;
    const float wl = g_ui.combo_w / sc;  // logical width
    const float row_h = 25.0f;
    const float hl = static_cast<float>(n) * row_h + 6.0f;
    ImGui::SetNextWindowPos(ImVec2(std::floor(g_ui.combo_x), std::floor(g_ui.combo_y)));
    ImGui::SetNextWindowSize(ImVec2(g_ui.combo_w, hl * sc));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    if (ImGui::Begin("##kryon_combo_popup", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                         ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus)) {
        Ui u;
        u.dl = ImGui::GetWindowDrawList();
        u.ox = ImGui::GetWindowPos().x;
        u.oy = ImGui::GetWindowPos().y;
        u.sc = sc;
        u.Box(0.0f, 0.0f, wl, hl, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        bool clicked_any = false;
        for (int i = 0; i < n; ++i) {
            const float ry = 3.0f + static_cast<float>(i) * row_h;
            char id[24];
            std::snprintf(id, sizeof(id), "##opt_%d", i);
            bool hov = false, clicked = false;
            u.Hit(id, 1.0f, ry, wl - 2.0f, row_h, &hov, nullptr, &clicked);
            if (hov) u.Rect(1.0f, ry, wl - 1.0f, ry + row_h, IM_COL32(28, 44, 72, 255));
            const ImU32 col = i == g_ui.combo_cur ? C_ACCENT : C_TEXT;
            u.TextLine(9.0f, ry, row_h, 11.5f, col, g_ui.combo_opts[static_cast<size_t>(i)].c_str(), false);
            if (clicked) {
                const std::string key = g_ui.combo_key;
                const int idx = i;
                if (key == "aim_profile") rt.settings.SetInt("aim_profile", idx);
                else {
                    rt.settings.SetInt(key, idx);
                    ApplyReal(rt, key, idx);
                }
                SaveNow(rt);
                clicked_any = true;
            }
        }
        const bool inside = ImGui::IsWindowHovered();
        if (clicked_any) g_ui.combo_key.clear();
        else if (ImGui::IsMouseClicked(0) && !inside) g_ui.combo_key.clear();
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void DrawModal(state::Runtime& rt) {
    if (g_ui.modal.empty()) return;
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    if (ImGui::Begin("##kryon_modal", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                         ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus)) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(2, 5, 10, 199));
        const float sc = g_ui.sc > 0.2f ? g_ui.sc : 1.0f;
        const float dispW = io.DisplaySize.x / sc, dispH = io.DisplaySize.y / sc;
        const float card_w = std::min(680.0f, dispW - 40.0f);
        // measure card height
        Ui mu;
        mu.measure = true;
        mu.sc = sc;
        Flow mf{mu, 16.0f, 48.0f, card_w - 32.0f};
        DrawModalContent(rt, mu, mf);
        const float card_h = std::min((mf.y - mf.gap) + 26.0f, dispH - 48.0f);
        const float cx = std::floor((io.DisplaySize.x - card_w * sc) * 0.5f);
        const float cy = std::floor((io.DisplaySize.y - card_h * sc) * 0.5f);
        {
            Ui chrome;
            chrome.dl = dl;
            chrome.ox = cx;
            chrome.oy = cy;
            chrome.sc = sc;
            chrome.Box(0.0f, 0.0f, card_w, card_h, IM_COL32(10, 17, 30, 255), IM_COL32(43, 63, 97, 255), 5.0f);
        }

        Ui u;
        u.dl = dl;
        u.ox = cx;
        u.oy = cy;
        u.sc = sc;
        // header
        const float head_h = 34.0f;
        u.TextLine(16.0f, 8.0f, head_h, 12.5f, C_BRIGHT, ModalTitle(g_ui.modal), true);
        const float bw = 52.0f, bh = 24.0f, bx = card_w - 16.0f - bw, by = 8.0f + (head_h - bh) * 0.5f;
        bool hov = false;
        const bool done = u.Hit("##modal_done", bx, by, bw, bh, &hov, nullptr);
        if (done) {
            g_ui.pending.push_back([] { g_ui.modal.clear(); });
        }
        u.Box(bx, by, bx + bw, by + bh, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        u.TextLine(bx, by, bh, 11.5f, C_TEXT, "Done", false, 1, bw);
        u.Rect(0.0f, 8.0f + head_h + 4.0f, card_w, 8.0f + head_h + 5.0f, C_INNER_BORDER);

        Flow f{u, 16.0f, 8.0f + head_h + 14.0f + 8.0f, card_w - 32.0f};
        DrawModalContent(rt, u, f);

        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) g_ui.pending.push_back([] { g_ui.modal.clear(); });
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void DrawToast(state::Runtime& rt) {
    if (rt.now >= g_ui.toast_until || g_ui.toast_title.empty()) return;
    ImGui::SetNextWindowPos(ImVec2(24, 92));
    ImGui::SetNextWindowSize(ImVec2(240, 48));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    if (ImGui::Begin("##kryon_toast", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                         ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoFocusOnAppearing |
                         ImGuiWindowFlags_NoBringToFrontOnFocus)) {
        Ui u;
        u.dl = ImGui::GetWindowDrawList();
        u.ox = ImGui::GetWindowPos().x;
        u.oy = ImGui::GetWindowPos().y;
        const float w = 240.0f, h = 48.0f;
        u.Box(0.0f, 0.0f, w, h, IM_COL32(10, 17, 30, 255), IM_COL32(43, 63, 97, 255), 2.0f);
        u.Rect(1.0f, 1.0f, 4.0f, h - 1.0f, C_ACCENT);
        u.TextLine(14.0f, 6.0f, 18.0f, 12.0f, C_ACCENT, g_ui.toast_title.c_str(), true);
        u.TextLine(14.0f, 24.0f, 18.0f, 11.5f, C_MUTED, g_ui.toast_body.c_str(), false);
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

}  // namespace

void SyncInitial(state::Runtime& rt) {
    static const char* const kBoolKeys[] = {
        "aim_en", "aim_vis", "aim_norec", "aim_nospr", "trig_en", "draw_fov", "vis_box", "vis_boxfill",
        "vis_skel", "vis_line", "vis_dist", "vis_hp", "vis_wep", "rad_en", "arr_en", "wesp_air",
        "wesp_veh", "wesp_chest", "wesp_dead", "stream_en"};
    for (const char* k : kBoolKeys) ApplyReal(rt, k);
    static const char* const kFloatKeys[] = {"aim_fov", "trig_del", "trig_max", "rad_rng", "rad_sz", "item_rng"};
    for (const char* k : kFloatKeys) ApplyReal(rt, k);
    ApplyReal(rt, "aim_prio_sel", rt.settings.GetInt("aim_prio_sel"));
    ApplyReal(rt, "aim_bone_sel", rt.settings.GetInt("aim_bone_sel"));
}

void DrawKryon(state::Runtime& rt) {
    EnsureFonts();
    PollCapture(rt);
    g_ui.synced = true;  // SyncInitial() already ran during InitCore (settings load)

    ImGuiIO& io = ImGui::GetIO();
    static bool styled = false;
    if (!styled) {
        SetupStyle(ImGui::GetStyle());
        styled = true;
    }

    // measure pass (layout is logical; fit-scale to the actual game viewport below)
    Ui mu;
    mu.measure = true;
    const TabLayout lay = LayoutAll(rt, mu, true);
    float sc = 1.0f;
    if (io.DisplaySize.x > 64.0f && io.DisplaySize.y > 64.0f) {
        sc = std::min(1.0f, std::min((io.DisplaySize.x - 16.0f) / kMenuW, (io.DisplaySize.y - 12.0f) / lay.height));
        if (sc < 0.55f) sc = 0.55f;
    }
    g_ui.sc = sc;
    const float mw = kMenuW * sc, mh = lay.height * sc;
    const float ox = std::floor((io.DisplaySize.x - mw) * 0.5f);
    const float oy = std::floor(std::max(6.0f, (io.DisplaySize.y - mh) * 0.5f));

    ImGui::SetNextWindowPos(ImVec2(ox, oy));
    ImGui::SetNextWindowSize(ImVec2(mw, mh));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    if (ImGui::Begin("##kryon_menu", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoBringToFrontOnFocus)) {
        Ui u;
        u.dl = ImGui::GetWindowDrawList();
        u.ox = ox;
        u.oy = oy;
        u.sc = sc;
        // paint backgrounds first
        u.Box(0.0f, 0.0f, kMenuW, lay.height, C_WIN_BG, C_WIN_BORDER, 6.0f);
        u.Box(14.0f, 40.0f, 846.0f, lay.inner_bottom, C_INNER_BG, C_INNER_BORDER, 3.0f);
        // content pass
        LayoutAll(rt, u, false);
        // footer
        const float fy = lay.inner_bottom + 8.0f;
        const bool dirty = rt.settings.Dirty();
        u.TextLine(14.0f, fy, 28.0f, 11.5f, dirty ? C_ACCENT : C_MUTED, dirty ? "Unsaved changes" : "All changes saved", false);
        const float sbw = 89.0f, sbx = 846.0f - sbw;
        bool hov = false;
        if (u.Hit("##footer_save", sbx, fy, sbw, 28.0f, &hov, nullptr)) {
            if (!rt.settings_path.empty()) config::SaveFile(rt.settings, rt.settings_path);
            rt.settings.ClearDirty();
        }
        u.Box(sbx, fy, sbx + sbw, fy + 28.0f, C_FIELD_BG, C_FIELD_BORDER, 2.0f);
        u.TextLine(sbx, fy, 28.0f, 11.5f, C_TEXT, "Save config", false, 1, sbw);
    }
    ImGui::End();
    ImGui::PopStyleVar();

    DrawModal(rt);
    DrawComboPopup(rt);
    DrawToast(rt);

    // apply deferred layout-affecting clicks
    if (!g_ui.pending.empty()) {
        auto list = std::move(g_ui.pending);
        g_ui.pending.clear();
        for (auto& fn : list) fn();
    }
}

}  // namespace troy::menu
