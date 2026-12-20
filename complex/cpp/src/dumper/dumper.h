#pragma once

#include <map>
#include <string>

namespace troy::bridge {
class BridgeServer;
}

namespace troy::dumper {

// Coordinates the table-dump phase: asks the in-game agent to dump a table (weapons, entities,
// sockets, camera) and persists the JSON payload under <output dir>/<kind>.json while updating
// the runtime SchemaRegistry.
class Dumper {
  public:
    explicit Dumper(bridge::BridgeServer* bridge = nullptr);

    void SetBridge(bridge::BridgeServer* bridge) { bridge_ = bridge; }
    void SetOutputDir(const std::string& dir) { output_dir_ = dir; }
    const std::string& OutputDir() const { return output_dir_; }

    // Sends {"t":"action","name":"dump","kind":kind} to the agent.
    bool Request(const std::string& kind) const;

    // Handles an incoming {"t":"dump","kind":...,"data":...} line from the agent.
    // Returns true when the message was a dump and was persisted.
    bool HandleMessage(const std::string& json_line);

    // Last saved file for a kind (empty when never dumped).
    std::string LastFile(const std::string& kind) const;

  private:
    bridge::BridgeServer* bridge_ = nullptr;
    std::string output_dir_ = "dumps";
    std::map<std::string, std::string> last_files_;
};

}  // namespace troy::dumper
