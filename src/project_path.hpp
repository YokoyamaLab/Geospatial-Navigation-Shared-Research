#ifndef PROJECT_PATH_HPP
#define PROJECT_PATH_HPP

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace geospatial {

// Returns the real path of `path` (".." and links resolved); throws if it is outside `root` or cannot be checked.
inline std::filesystem::path inside_project(const std::filesystem::path& path,
                                            const std::filesystem::path& root = PROJECT_ROOT_DIR) {
    const std::runtime_error refused(path.string() + ": outside the project");
    const std::filesystem::path full = std::filesystem::absolute(path);
    if (full.root_name().native().size() > 2) throw refused;  // more than "C:": a network path, not even looked at

    const std::filesystem::path real_root = std::filesystem::canonical(root);
    const std::filesystem::path real = std::filesystem::weakly_canonical(full);
    if (std::mismatch(real_root.begin(), real_root.end(), real.begin(), real.end()).first != real_root.end()) throw refused;

    for (std::filesystem::path part = real; part != real_root; part = part.parent_path())
        if (std::filesystem::exists(std::filesystem::symlink_status(part)) && !std::filesystem::exists(part))
            throw refused;  // a link to nothing: it could lead anywhere
    return real;
}

}  // namespace geospatial

#endif  // PROJECT_PATH_HPP
