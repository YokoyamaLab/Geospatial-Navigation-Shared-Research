#ifndef STRUCTURES_META_AGENT_HPP
#define STRUCTURES_META_AGENT_HPP

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Structures/graph.hpp"
#include "Structures/physical_environment.hpp"
#include "Structures/simulation_ids.hpp"

namespace geospatial {

struct Mobility {
    double speed_mps = 0.0;
    std::vector<std::string> zones;
    std::vector<std::string> stops;
    std::size_t capacity = 0;
};

class MetaAgent {
public:
    MetaAgent(AgentId id, std::string name, std::string type, Mobility mobility, GeoId node);

    AgentId id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& type() const { return type_; }
    const Mobility& mobility() const { return mobility_; }
    const std::set<TaskId>& tasks() const { return tasks_; }
    GeoId position() const { return position_; }
    bool is_moving() const { return on_edge_; }
    const std::vector<MetaAgent>& members() const { return members_; }

    bool can_use(const PhysicalEnvironment::Edge& edge) const;
    bool can_stop(const PhysicalEnvironment::Node& node) const;
    void take_task(TaskId task);
    void drop_task(TaskId task);
    void start_edge(const PhysicalEnvironment& environment, GeoId edge);
    void arrive(const PhysicalEnvironment& environment);
    void merge(const PhysicalEnvironment& environment, MetaAgent&& member);
    MetaAgent split(const PhysicalEnvironment& environment, AgentId member);

private:
    static bool has_tag(const std::map<std::string, std::string>& tags, const std::vector<std::string>& wanted);
    void require_stop(const PhysicalEnvironment& environment, const char* error) const;
    void set_position(GeoId where, bool on_edge);

    AgentId id_ = 0;
    std::string name_;
    std::string type_;
    Mobility mobility_;
    std::set<TaskId> tasks_;
    GeoId position_ = 0;
    bool on_edge_ = false;
    std::vector<MetaAgent> members_;
};

}  // namespace geospatial

#endif  // STRUCTURES_META_AGENT_HPP
