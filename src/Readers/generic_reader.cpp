#include "Readers/generic_reader.hpp"

#include <fstream>
#include <stdexcept>

namespace geospatial {

// Opens and parses `file`, then checks that its "script" and "version" are the expected ones.
GenericReader::GenericReader(const std::filesystem::path& file, const std::string& script, int version)
    : file_(file) {
    std::ifstream in(file);
    if (!in) throw std::runtime_error(file.string() + ": cannot open the file");
    try {
        json_ = nlohmann::json::parse(in);
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(file.string() + ": not valid JSON: " + e.what());
    }

    if (get<std::string>("script") != script) fail("script", "must be \"" + script + "\"");
    if (get<double>("version") != version) fail("version", "must be " + std::to_string(version));
}

// Throws the error "file: key: problem".
void GenericReader::fail(const std::string& key, const std::string& problem) const {
    throw std::runtime_error(file_.string() + ": " + key + ": " + problem);
}

}  // namespace geospatial
