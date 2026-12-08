#include "Structures/meta_agent.hpp"
#include "Structures/meta_agent/meta_agent_test_environment.hpp"
#include "test_support.hpp"

#include <stdexcept>
#include <utility>

using namespace geospatial;

namespace {

void test_user_walks_rides_then_gets_off() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent user = user_at(1);
    user.take_task(7);
    user.start_edge(environment, 1);
    user.arrive(environment);

    MetaAgent car = car_at(2);
    car.merge(environment, std::move(user));
    car.start_edge(environment, 3);
    car.arrive(environment);
    const MetaAgent off = car.split(environment, 1);
    CHECK(off.position() == 3 && off.tasks().contains(7));
    CHECK(off.mobility().speed_mps == 1.3);
    CHECK(car.position() == 3 && car.members().empty());
}

void test_meta_agent_inside_a_meta_agent() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent car = car_at(3);
    car.merge(environment, user_at(3));
    MetaAgent train = train_at(3);
    train.merge(environment, std::move(car));

    train.start_edge(environment, 4);
    CHECK(train.members()[0].position() == 4 && train.members()[0].is_moving());
    CHECK(train.members()[0].members()[0].position() == 4 && train.members()[0].members()[0].is_moving());
    train.arrive(environment);
    CHECK(train.members()[0].members()[0].position() == 4 && !train.members()[0].members()[0].is_moving());

    MetaAgent car_back = train.split(environment, 2);
    CHECK(car_back.position() == 4 && car_back.mobility().speed_mps == 20.0);
    CHECK_THROWS(car_back.split(environment, 1), std::logic_error);
    CHECK(car_back.members().size() == 1 && car_back.members()[0].position() == 4);
}

void test_capacity_counts_direct_members() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent bus(6, "bus", "bus", {10.0, {"highway=primary"}, {"amenity=parking"}, 2}, 2);
    bus.merge(environment, user_at(2, 1));
    bus.merge(environment, user_at(2, 4));
    CHECK_THROWS(bus.merge(environment, user_at(2, 5)), std::logic_error);
    CHECK(bus.split(environment, 1).id() == 1);
    bus.merge(environment, user_at(2, 5));
    CHECK(bus.members().size() == 2 && bus.members()[0].id() == 4 && bus.members()[1].id() == 5);
}

}  // namespace

int main() {
    RUN(test_user_walks_rides_then_gets_off);
    RUN(test_meta_agent_inside_a_meta_agent);
    RUN(test_capacity_counts_direct_members);
    return test_report();
}
