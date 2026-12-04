#include "Savers/generic_saver.hpp"

#include <exception>
#include <fstream>
#include <string>

namespace geospatial {

// Writes `json` into `file`, creating its folders; returns true if everything was written.
bool GenericSaver::write_json(const std::filesystem::path& file, const nlohmann::json& json) const {
    try {
        const std::string text = json.dump();  // first, so a JSON that cannot be written leaves no file
        if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
        std::ofstream out(file);
        out << text;
        out.close();
        return !out.fail();
    } catch (const std::exception&) {  // folder that cannot be created, text that is not UTF-8...
        return false;
    }
}

}  // namespace geospatial
