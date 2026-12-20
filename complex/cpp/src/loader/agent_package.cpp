#include "loader/agent_package.h"

#include "common/log.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace troy::loader {
namespace {

void ScanDir(const std::string& dir, const std::string& rel, std::vector<AgentModule>& out) {
    WIN32_FIND_DATAA fd;
    const std::string pattern = dir + "\\*";
    HANDLE h = FindFirstFileA(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const std::string name = fd.cFileName;
        if (name == "." || name == "..") continue;
        const std::string full = dir + "\\" + name;
        const std::string rel_child = rel.empty() ? name : rel + "/" + name;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ScanDir(full, rel_child, out);
            continue;
        }
        const size_t n = name.size();
        if (n < 4 || name.compare(n - 3, 3, ".py") != 0) continue;
        if (name == "__init__.py") continue;

        std::ifstream in(full.c_str(), std::ios::binary);
        if (!in.is_open()) continue;
        std::stringstream ss;
        ss << in.rdbuf();

        AgentModule m;
        m.relpath = rel_child;
        std::string dotted = rel_child;
        std::replace(dotted.begin(), dotted.end(), '/', '.');
        dotted.erase(dotted.size() - 3);  // strip ".py"
        m.name = dotted;
        m.source = ss.str();
        out.push_back(m);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

int Depth(const std::string& module_name) {
    return static_cast<int>(std::count(module_name.begin(), module_name.end(), '.'));
}

}  // namespace

bool AgentPackage::Scan(const std::string& agent_dir) {
    root_ = agent_dir;
    modules_.clear();
    const std::string troy = agent_dir + "\\troy";
    ScanDir(troy, "troy", modules_);
    // parents before children
    std::sort(modules_.begin(), modules_.end(), [](const AgentModule& a, const AgentModule& b) {
        const int da = Depth(a.name), db = Depth(b.name);
        if (da != db) return da < db;
        return a.name < b.name;
    });
    TROY_LOG_INFO("agent", "found %u modules in %s", static_cast<unsigned>(modules_.size()), agent_dir.c_str());
    return !modules_.empty();
}

std::string AgentPackage::PyRepr(const std::string& src) {
    // Single-quoted Python 2 string literal with escapes; keeps the snippet safe for exec over TCP.
    std::string out;
    out.reserve(src.size() + 32);
    out.push_back('\'');
    for (unsigned char c : src) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\'': out += "\\'"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 32 || c > 126) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\x%02x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('\'');
    return out;
}

std::string AgentPackage::BuildModuleSnippet(const AgentModule& m) {
    std::string s;
    s += "import sys, types, cdrevive\n";
    s += "_parts = '" + m.name + "'.split('.')\n";
    s += "for _i in range(1, len(_parts)):\n";
    s += "    _pn = '.'.join(_parts[:_i])\n";
    s += "    if _pn not in sys.modules:\n";
    s += "        _pm = types.ModuleType(str(_pn))\n";
    s += "        _pm.__path__ = []\n";
    s += "        sys.modules[_pn] = _pm\n";
    s += "_m = types.ModuleType('" + m.name + "')\n";
    s += "_m.__file__ = '" + m.relpath + "'\n";
    s += "sys.modules['" + m.name + "'] = _m\n";
    s += "exec cdrevive.compile(" + PyRepr(m.source) + ", '" + m.relpath + "', 'exec') in _m.__dict__\n";
    s += "_parent = sys.modules.get('.'.join(_parts[:-1])) if len(_parts) > 1 else None\n";
    s += "if _parent is not None:\n";
    s += "    setattr(_parent, _parts[-1], _m)\n";
    s += "print 'TROYMOD " + m.name + " ok'\n";
    return s;
}

std::string AgentPackage::BuildStartSnippet() {
    return "import sys\n"
           "_rt = sys.modules.get('troy.runtime')\n"
           "if _rt is None:\n"
           "    print 'TROY_START fail no-runtime-module'\n"
           "else:\n"
           "    print 'TROY_START ' + str(_rt.start())\n";
}

std::string AgentPackage::BuildDumpSnippet(const std::string& out_dir, const std::string& kind) {
    std::string dir = out_dir;
    std::string out;
    out += "import sys\n";
    out += "_d = sys.modules.get('troy.dumper.dump')\n";
    out += "if _d is None:\n";
    out += "    print 'TROY_DUMP fail no-dumper-module'\n";
    out += "else:\n";
    out += "    print 'TROY_DUMP ' + str(_d.dump_all(" + PyRepr(dir) + ", " + PyRepr(kind) + "))\n";
    return out;
}

std::string FindAgentDir(const std::string& exe_dir) {
    const std::string candidates[] = {
        exe_dir + "\\agent",
        exe_dir + "\\..\\agent",
        exe_dir + "\\..\\..\\agent",
        exe_dir + "\\..\\..\\..\\agent",
    };
    for (const auto& c : candidates) {
        const DWORD attr = GetFileAttributesA((c + "\\troy").c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) return c;
    }
    return exe_dir + "\\agent";
}

}  // namespace troy::loader
