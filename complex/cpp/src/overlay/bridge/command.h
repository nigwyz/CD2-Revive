#pragma once

#include <string>

namespace troy::config {
class Store;
}

namespace troy::bridge {

// {"t":"settings","values":{...}}
std::string BuildSettingsCommand(const config::Store& store);

// {"t":"input","aim_down":bool,"panic":bool}
std::string BuildInputCommand(bool aim_down, bool panic);

// {"t":"action","name":"teleport","dist":12.5}
std::string BuildTeleportCommand(float dist_m);

// {"t":"action","name":"dump","kind":"weapons"}
std::string BuildDumpCommand(const std::string& kind);

}  // namespace troy::bridge
