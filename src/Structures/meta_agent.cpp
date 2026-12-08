#include "Structures/meta_agent.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace geospatial {

MetaAgent::MetaAgent(AgentId id, std::string name, std::string type, Mobility mobility, GeoId node)
    : id_(id), name_(std::move(name)), type_(std::move(type)), mobility_(std::move(mobility)), position_(node) {
    if (!(mobility_.speed_mps > 0.0)) throw std::invalid_argument("MetaAgent: speed_mps must be above 0");
}

bool MetaAgent::has_tag(const std::map<std::string, std::string>& tags, const std::vector<std::string>& wanted) {
    for (const std::string& tag : wanted) {
        const std::size_t equal = tag.find('=');
        const auto it = tags.find(tag.substr(0, equal));
        if (it != tags.end() && it->second == tag.substr(equal + 1)) return true;
    }
    return false;
}

bool MetaAgent::can_use(const PhysicalEnvironment::Edge& edge) const {
    return has_tag(edge.tags, mobility_.zones);
}

bool MetaAgent::can_stop(const PhysicalEnvironment::Node& node) const {
    if (mobility_.stops.size() == 1 && mobility_.stops[0] == "*")
        return std::any_of(node.out_edges.begin(), node.out_edges.end(),
                           [this](const PhysicalEnvironment::Edge* edge) { return can_use(*edge); });
    return has_tag(node.tags, mobility_.stops);
}

void MetaAgent::take_task(TaskId task) {
    if (!tasks_.insert(task).second) throw std::invalid_argument("MetaAgent::take_task: task already taken");
}

void MetaAgent::drop_task(TaskId task) {
    if (tasks_.erase(task) == 0) throw std::invalid_argument("MetaAgent::drop_task: task not taken");
}

void MetaAgent::start_edge(const PhysicalEnvironment& environment, GeoId edge) {
    if (is_moving()) throw std::logic_error("MetaAgent::start_edge: already on an edge");
    const PhysicalEnvironment::Node* here = environment.node(position_);
    if (!here) throw std::invalid_argument("MetaAgent::start_edge: its node is not in the environment");
    const auto leaving = std::find_if(here->out_edges.begin(), here->out_edges.end(),
                                      [edge](const PhysicalEnvironment::Edge* out) { return out->id == edge; });
    if (leaving == here->out_edges.end())
        throw std::invalid_argument("MetaAgent::start_edge: the edge does not leave its node");
    if (!can_use(**leaving)) throw std::invalid_argument("MetaAgent::start_edge: the edge is outside its zones");
    set_position(edge, true);
}

void MetaAgent::arrive(const PhysicalEnvironment& environment) {
    if (!is_moving()) throw std::logic_error("MetaAgent::arrive: not on an edge");
    const PhysicalEnvironment::Edge* edge = environment.edge(position_);
    if (!edge) throw std::invalid_argument("MetaAgent::arrive: its edge is not in the environment");
    set_position(edge->target->id, false);
}

void MetaAgent::require_stop(const PhysicalEnvironment& environment, const char* error) const {
    if (is_moving()) throw std::logic_error(error);
    const PhysicalEnvironment::Node* here = environment.node(position_);
    if (!here || !can_stop(*here)) throw std::logic_error(error);
}

void MetaAgent::merge(const PhysicalEnvironment& environment, MetaAgent&& member) {
    if (member.id_ == id_) throw std::invalid_argument("MetaAgent::merge: an agent cannot merge with itself");
    require_stop(environment, "MetaAgent::merge: not on one of its stops");
    if (member.is_moving() || member.position_ != position_)
        throw std::logic_error("MetaAgent::merge: the member is not on its node");
    if (members_.size() >= mobility_.capacity) throw std::logic_error("MetaAgent::merge: no room left");
    members_.push_back(std::move(member));
}

MetaAgent MetaAgent::split(const PhysicalEnvironment& environment, AgentId member) {
    require_stop(environment, "MetaAgent::split: not on one of its stops");
    const auto it = std::find_if(members_.begin(), members_.end(),
                                 [member](const MetaAgent& m) { return m.id_ == member; });
    if (it == members_.end()) throw std::invalid_argument("MetaAgent::split: not a member");
    MetaAgent out = std::move(*it);
    members_.erase(it);
    return out;
}

void MetaAgent::set_position(GeoId where, bool on_edge) {
    position_ = where;
    on_edge_ = on_edge;
    for (MetaAgent& member : members_) member.set_position(where, on_edge);
}

}  // namespace geospatial
