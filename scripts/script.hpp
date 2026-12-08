#ifndef SCRIPTS_SCRIPT_HPP
#define SCRIPTS_SCRIPT_HPP

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace geospatial {

using Path = std::filesystem::path;

struct Script {
    std::string name;
    std::vector<std::string> query_folders;  // main asks one query in each, in this order
    std::function<bool(const Path& data, const std::vector<Path>& queries)> run;
};

inline std::vector<Script>& cpp_scripts() {
    static std::vector<Script> scripts;
    return scripts;
}

struct AddScript {
    AddScript(const Script& script) { cpp_scripts().push_back(script); }
};

}  // namespace geospatial

#endif  // SCRIPTS_SCRIPT_HPP
