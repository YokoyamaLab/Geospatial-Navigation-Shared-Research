#ifndef SCRIPTS_CHOOSE_FILE_HPP
#define SCRIPTS_CHOOSE_FILE_HPP

#include <filesystem>
#include <istream>
#include <ostream>
#include <string>

// Details: explainations/scripts/choose_file.md

namespace geospatial {

// Lists the .json files of `folder` (sorted by name) under `title`, then reads the number of one from `in`;
// returns its path, or an empty path if there is none or the answer is not one of the numbers.
// Use: choose_file("data/query/osmtograph", "OSM -> Graph query", std::cin, std::cout)
std::filesystem::path choose_file(const std::filesystem::path& folder, const std::string& title, std::istream& in,
                                  std::ostream& out);

}  // namespace geospatial

#endif  // SCRIPTS_CHOOSE_FILE_HPP
