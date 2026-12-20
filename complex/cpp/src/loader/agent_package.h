#pragma once

#include <string>
#include <vector>

namespace troy::loader {

struct AgentModule {
    std::string name;    // e.g. "troy.game.camera"
    std::string relpath; // e.g. "troy/game/camera.py"
    std::string source;
};

// Loads the multi-file Python agent (agent/troy/**/*.py) and produces dev-console snippets that
// register every module in sys.modules inside the game process (Python 2.7 safe: no builtin compile).
class AgentPackage {
  public:
    bool Scan(const std::string& agent_dir);
    const std::vector<AgentModule>& Modules() const { return modules_; }
    const std::string& Root() const { return root_; }

    static std::string PyRepr(const std::string& src);
    static std::string BuildModuleSnippet(const AgentModule& module);
    static std::string BuildStartSnippet();
    static std::string BuildDumpSnippet(const std::string& out_dir, const std::string& kind);

  private:
    std::string root_;
    std::vector<AgentModule> modules_;
};

// Auto-detects the agent folder from the loader/exe directory.
std::string FindAgentDir(const std::string& exe_dir);

}  // namespace troy::loader
