#include "Loaders/generic_loader.hpp"

#include <stdexcept>
#include <string>

#include <zlib.h>

#include "project_path.hpp"

namespace geospatial {

// Returns the JSON of `file`, compressed (.gz) or not; throws "file: problem" if it cannot be opened or is not valid JSON.
nlohmann::json GenericLoader::read_json(const std::filesystem::path& file) const {
    const gzFile in = gzopen(inside_project(file).string().c_str(), "rb");
    if (in == nullptr) throw std::runtime_error(file.string() + ": cannot open the file");
    std::string text;
    std::string part(1'000'000, '\0');
    int size = 0;
    while ((size = gzread(in, part.data(), static_cast<unsigned>(part.size()))) > 0) text.append(part, 0, size);
    if (gzclose(in) != Z_OK || size < 0) throw std::runtime_error(file.string() + ": cannot read the file");
    try {
        return nlohmann::json::parse(text);
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(file.string() + ": not valid JSON: " + e.what());
    }
}

}  // namespace geospatial
