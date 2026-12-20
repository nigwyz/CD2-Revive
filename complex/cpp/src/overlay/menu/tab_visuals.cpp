#include "overlay/menu/tabs.h"

#include "overlay/menu/widgets.h"
#include "overlay/state.h"

#include <cstdio>

namespace troy::menu {

void DrawVisualsTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected) {
    DrawRowList(cv, rt, config::Tab::Visuals, left, right, y_top, first, count, selected);
}

std::string VisualsStatus(const state::Runtime& rt) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "enemies %d  visible %d  team %d", rt.snapshot.count_enemy,
                  rt.snapshot.count_visible, rt.snapshot.count_team);
    return buf;
}

}  // namespace troy::menu
