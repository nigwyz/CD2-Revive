#include "overlay/menu/tabs.h"

#include "overlay/menu/widgets.h"
#include "overlay/state.h"

#include <cstdio>

namespace troy::menu {

void DrawMiscTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected) {
    DrawRowList(cv, rt, config::Tab::Misc, left, right, y_top, first, count, selected);
}

std::string MiscStatus(const state::Runtime& rt) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "agent %s  frames %lu", rt.bridge.Connected() ? "live" : "off",
                  static_cast<unsigned long>(rt.frames));
    return buf;
}

}  // namespace troy::menu
