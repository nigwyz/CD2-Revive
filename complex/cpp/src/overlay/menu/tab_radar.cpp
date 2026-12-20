#include "overlay/menu/tabs.h"

#include "overlay/menu/widgets.h"
#include "overlay/state.h"

#include <cstdio>

namespace troy::menu {

void DrawRadarTab(render::Canvas& cv, const state::Runtime& rt, float left, float right, float y_top, int first, int count, int selected) {
    DrawRowList(cv, rt, config::Tab::Radar, left, right, y_top, first, count, selected);
}

std::string RadarStatus(const state::Runtime& rt) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "range %gm  north lock %s  adv UAV %s",
                  static_cast<double>(rt.settings.GetFloat("radar_range_m", 120.0f)),
                  rt.settings.GetBool("radar_north_lock", false) ? "on" : "off",
                  rt.settings.GetBool("adv_uav", true) ? "on" : "off");
    return buf;
}

}  // namespace troy::menu
