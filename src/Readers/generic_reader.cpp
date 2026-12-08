#include "Readers/generic_reader.hpp"

#include <fstream>
#include <stdexcept>

#include "project_path.hpp"

namespace geospatial {

// Opens and parses `file`, then checks that its "script" and "version" are the expected ones.
GenericReader::GenericReader(const std::filesystem::path& file, const std::string& script, int version)
    : file_(file) {
    std::ifstream in(inside_project(file));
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

// Throws if the box (degrees) leaves the Earth or is empty: needs min_lat < max_lat and min_lon < max_lon.
void GenericReader::check_box(double min_lat, double min_lon, double max_lat, double max_lon) const {
    if (min_lat < -90 || max_lat > 90) fail("min_lat, max_lat", "must be in [-90, 90]");
    if (min_lon < -180 || max_lon > 180) fail("min_lon, max_lon", "must be in [-180, 180]");
    if (min_lat >= max_lat) fail("max_lat", "must be greater than min_lat");
    if (min_lon >= max_lon) fail("max_lon", "must be greater than min_lon");
}

}  // namespace geospatial
