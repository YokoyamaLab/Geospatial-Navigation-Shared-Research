#ifndef LOADERS_GENERIC_LOADER_HPP
#define LOADERS_GENERIC_LOADER_HPP

#include <filesystem>

#include <nlohmann/json.hpp>

namespace geospatial {

// Generic class of the loaders: reads one JSON file.
// Every loader inherits from it.
class GenericLoader {
protected:
    // Returns the JSON of `file`, compressed (.gz) or not; throws "file: problem" if it cannot be opened or is not valid JSON.
    nlohmann::json read_json(const std::filesystem::path& file) const;
};

}  // namespace geospatial

#endif  // LOADERS_GENERIC_LOADER_HPP
