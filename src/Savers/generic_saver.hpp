#ifndef SAVERS_GENERIC_SAVER_HPP
#define SAVERS_GENERIC_SAVER_HPP

#include <filesystem>

#include <nlohmann/json.hpp>

namespace geospatial {

// Generic class of the savers: writes one JSON file and says whether it worked.
// Every saver inherits from it.
class GenericSaver {
protected:
    // Writes `json` into `file`, creating its folders, compressed if it ends with .gz; returns true if everything was written.
    bool write_json(const std::filesystem::path& file, const nlohmann::json& json) const;
};

}  // namespace geospatial

#endif  // SAVERS_GENERIC_SAVER_HPP
