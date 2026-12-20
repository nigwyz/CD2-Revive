#include "overlay/menu/tabs.h"

#include "overlay/menu/widgets.h"
#include "overlay/state.h"

#include <cstdio>

namespace troy::menu {

void DrawAimbotTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected) {
    DrawRowList(cv, rt, config::Tab::Aimbot, left, right, y_top, first, count, selected);
}

std::string AimbotStatus(const state::Runtime& rt) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "gun gt=%d %s  target #%d", rt.snapshot.gun_type,
                  rt.snapshot.weapon_name.empty() ? "-" : rt.snapshot.weapon_name.c_str(), rt.snapshot.aim_target);
    return buf;
}

}  // namespace troy::menu
