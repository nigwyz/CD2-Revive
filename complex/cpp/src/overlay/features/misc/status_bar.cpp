#include "overlay/features/misc/status_bar.h"

#include "common/version.h"
#include "overlay/render/draw_list.h"
#include "overlay/render/style.h"
#include "overlay/state.h"

#include <cstdio>

namespace troy::features::misc {

void DrawStatusBar(const state::Runtime& rt, render::Canvas& cv) {
    if (!cv.Valid() || !rt.settings.GetBool("show_status", true)) return;
    const auto& s = rt.settings;
    const auto& snap = rt.snapshot;
    const bool connected = rt.bridge.Connected();
    const double age = rt.last_frame_ts > 0.0 ? (rt.now - rt.last_frame_ts) : 99.0;
    const bool live = connected && age < 1.5;

    const bool aim_on = s.GetBool("aimbot", false);
    const bool trig_on = s.GetBool("triggerbot", false);
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s v%s  AGENT:%s  E:%d V:%d T:%d  AIM:%s%s%s  %.0f fps",
                  TROY_NAME, TROY_VERSION, live ? "live" : (connected ? "wait" : "off"),
                  snap.count_enemy, snap.count_visible, snap.count_team,
                  aim_on ? (snap.aim_active ? "LOCK" : "ON") : "off",
                  trig_on ? " TRIG" : "",
                  rt.panic ? " PANIC" : "",
                  static_cast<double>(ImGui::GetIO().Framerate));
    render::Text(cv, cv.D(340.0f, 734.0f), IM_COL32(235, 240, 250, 235), cv.S(16.0f), buf, false, true);
}

}  // namespace troy::features::misc
