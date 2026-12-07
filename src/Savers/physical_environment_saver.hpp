#ifndef SAVERS_PHYSICAL_ENVIRONMENT_SAVER_HPP
#define SAVERS_PHYSICAL_ENVIRONMENT_SAVER_HPP

#include <filesystem>

#include "Readers/physical_environment_reader.hpp"
#include "Savers/generic_saver.hpp"
#include "Structures/physical_environment.hpp"

namespace geospatial {

// Saves a physical environment into one JSON file of an area folder (data/area), named after the experiment and
// the region of the physical environment query: <folder>/<experiment>_<region>.json. The file starts with its
// header "area" (experiment, region, box), then "edges" and "nodes" with every field.
// Use: bool ok = PhysicalEnvironmentSaver("data/area", PhysicalEnvironmentReader(query).read()).save(environment);
class PhysicalEnvironmentSaver : public GenericSaver {
public:
    // Keeps the area folder (data/area; another folder for the tests) and the settings naming the file.
    PhysicalEnvironmentSaver(const std::filesystem::path& folder, const PhysicalEnvironmentSettings& settings);

    // Returns the file written by save: <folder>/<experiment>_<region>.json.
    std::filesystem::path file() const;

    // Writes `environment` into file() (a file already there is replaced); returns false if it cannot be written.
    bool save(const PhysicalEnvironment& environment) const;

private:
    std::filesystem::path folder_;
    PhysicalEnvironmentSettings settings_;
};

}  // namespace geospatial

#endif  // SAVERS_PHYSICAL_ENVIRONMENT_SAVER_HPP
