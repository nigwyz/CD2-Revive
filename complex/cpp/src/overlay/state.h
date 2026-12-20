#pragma once

#include "dumper/dumper.h"
#include "overlay/bridge/bridge_server.h"
#include "overlay/bridge/snapshot.h"
#include "overlay/config/settings.h"

namespace troy::state {

// Process-wide runtime state shared by overlay, menu, features and bridge.
struct Runtime {
    config::Store settings;
    std::string settings_path;
    std::string dumps_dir;
    std::string agent_log_path;

    bridge::BridgeServer bridge;
    bridge::Snapshot snapshot;
    dumper::Dumper dumper;

    // menu
    bool menu_open = false;
    int menu_tab = 0;
    int menu_idx = 0;

    // input / control
    bool panic = false;              // END: hide everything + tell the agent to stop (runtime only)
    bool aim_down = false;           // raw aim key state sent to the agent each frame
    bool teleport_requested = false; // set by the menu "Teleport forward now" action
    std::string pending_dump;        // set by menu/loader to request a table dump

    // bookkeeping
    bool agent_was_connected = false;
    bool settings_sent_once = false;
    unsigned long long frames = 0;
    double now = 0.0;
    double last_frame_ts = 0.0;

    bool Hidden() const { return panic || settings.GetBool("hide_overlay", false); }
    float Scale() const { return 1.0f; }  // reserved for future UI scale option
};

Runtime& Get();

// Convenience accessors
inline config::Store& Settings() { return Get().settings; }

}  // namespace troy::state
