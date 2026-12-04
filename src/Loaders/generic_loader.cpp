#include "Loaders/generic_loader.hpp"

#include <fstream>
#include <stdexcept>

namespace geospatial {

// Returns the JSON of `file`; throws "file: problem" if it cannot be opened or is not valid JSON.
nlohmann::json GenericLoader::read_json(const std::filesystem::path& file) const {
    std::ifstream in(file);
    if (!in) throw std::runtime_error(file.string() + ": cannot open the file");
    try {
        return nlohmann::json::parse(in);
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(file.string() + ": not valid JSON: " + e.what());
    }
}

}  // namespace geospatial
