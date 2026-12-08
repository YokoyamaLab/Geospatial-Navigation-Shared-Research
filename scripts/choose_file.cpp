#include "scripts/choose_file.hpp"

#include <algorithm>
#include <vector>

#include "project_path.hpp"

namespace geospatial {

// Lists the .json files of `folder` (sorted by name) under `title`, then reads the number of one from `in`;
// returns its path, or an empty path if there is none or the answer is not one of the numbers.
std::filesystem::path choose_file(const std::filesystem::path& folder, const std::string& title, std::istream& in,
                                  std::ostream& out) {
    std::vector<std::filesystem::path> files;
    if (std::filesystem::is_directory(inside_project(folder)))
        for (const auto& entry : std::filesystem::directory_iterator(folder))
            if (entry.is_regular_file() && entry.path().extension() == ".json") files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    if (files.empty()) {
        out << "No file in " << folder.string() << "\n";
        return {};
    }

    out << title << " (" << folder.string() << "):\n";
    for (std::size_t i = 0; i < files.size(); ++i) out << "  " << i + 1 << ". " << files[i].filename().string() << "\n";
    out << "Number: ";
    std::string answer;
    in >> answer;  // empty if nothing can be read
    const bool digits = !answer.empty() && answer.size() <= 9 && answer.find_first_not_of("0123456789") == std::string::npos;
    if (!digits || std::stoul(answer) < 1 || std::stoul(answer) > files.size()) {
        out << "Not a number of the list\n";
        return {};
    }
    return files[std::stoul(answer) - 1];
}

}  // namespace geospatial
