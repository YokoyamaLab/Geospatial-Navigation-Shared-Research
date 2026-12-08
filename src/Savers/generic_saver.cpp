#include "Savers/generic_saver.hpp"

#include <exception>
#include <string>

#include <zlib.h>

namespace geospatial {

// Writes `json` into `file`, creating its folders, compressed if it ends with .gz; returns true if everything was written.
bool GenericSaver::write_json(const std::filesystem::path& file, const nlohmann::json& json) const {
    try {
        const std::string text = json.dump();  // first, so a JSON that cannot be written leaves no file
        if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
        const gzFile out = gzopen(file.string().c_str(), file.extension() == ".gz" ? "wb" : "wbT");  // T: not compressed
        if (out == nullptr) return false;
        const bool written = gzfwrite(text.data(), 1, text.size(), out) == text.size();
        return gzclose(out) == Z_OK && written;
    } catch (const std::exception&) {  // folder that cannot be created, text that is not UTF-8...
        return false;
    }
}

}  // namespace geospatial
