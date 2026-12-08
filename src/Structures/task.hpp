#ifndef STRUCTURES_TASK_HPP
#define STRUCTURES_TASK_HPP

#include <cstdint>
#include <string>

#include "Structures/graph.hpp"
#include "Structures/simulation_ids.hpp"

namespace geospatial {

struct Task {
    TaskId id = 0;
    std::string type;
    GeoId origin = 0;
    GeoId destination = 0;
    std::int64_t release_s = 0;
    std::int64_t deadline_s = 0;
};

}  // namespace geospatial

#endif  // STRUCTURES_TASK_HPP
