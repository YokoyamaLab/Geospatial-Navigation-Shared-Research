#include "Structures/meta_agent.hpp"
#include "Structures/meta_agent/meta_agent_test_environment.hpp"
#include "test_support.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

using namespace geospatial;

namespace {

void test_constructor() {
    const MetaAgent agent(5, "car_5", "car", {20.0, {"highway=primary"}, {"amenity=parking"}, 1}, 2);
    CHECK(agent.id() == 5);
    CHECK(agent.name() == "car_5");
    CHECK(agent.type() == "car");
    CHECK(agent.mobility().speed_mps == 20.0);
    CHECK(agent.mobility().zones.size() == 1 && agent.mobility().zones[0] == "highway=primary");
    CHECK(agent.mobility().stops.size() == 1 && agent.mobility().stops[0] == "amenity=parking");
    CHECK(agent.mobility().capacity == 1);
    CHECK(agent.tasks().empty());
    CHECK(agent.position() == 2 && !agent.is_moving());
    CHECK(agent.members().empty());

    CHECK_THROWS(MetaAgent(5, "a", "", {0.0, {}, {}, 0}, 2), std::invalid_argument);
    CHECK_THROWS(MetaAgent(5, "a", "", {-1.0, {}, {}, 0}, 2), std::invalid_argument);
    CHECK_THROWS(MetaAgent(5, "a", "", {std::numeric_limits<double>::quiet_NaN(), {}, {}, 0}, 2),
                 std::invalid_argument);
}

void test_can_use() {
    const PhysicalEnvironment environment = test_environment();
    const MetaAgent user = user_at(1);
    CHECK(user.can_use(*environment.edge(1)));
    CHECK(!user.can_use(*environment.edge(3)));
    CHECK(!user.can_use(*environment.edge(4)));
    CHECK(!MetaAgent(9, "nothing", "", {1.0, {}, {}, 0}, 1).can_use(*environment.edge(1)));
    CHECK(!MetaAgent(9, "key only", "", {1.0, {"highway"}, {}, 0}, 1).can_use(*environment.edge(1)));
}

void test_can_stop() {
    const PhysicalEnvironment environment = test_environment();
    const MetaAgent car = car_at(2);
    CHECK(car.can_stop(*environment.node(2)));
    CHECK(!car.can_stop(*environment.node(1)));
    CHECK(!car.can_stop(*environment.node(5)));

    const MetaAgent train = train_at(3);
    CHECK(train.can_stop(*environment.node(3)));
    CHECK(train.can_stop(*environment.node(4)));
    CHECK(!train.can_stop(*environment.node(2)));

    const MetaAgent star_and_tag(9, "", "", {1.0, {"railway=rail"}, {"*", "amenity=parking"}, 1}, 4);
    CHECK(!star_and_tag.can_stop(*environment.node(4)));
    CHECK(star_and_tag.can_stop(*environment.node(3)));
    CHECK(!user_at(2).can_stop(*environment.node(2)));
}

void test_take_task() {
    MetaAgent user = user_at(1);
    user.take_task(7);
    user.take_task(8);
    CHECK(user.tasks().size() == 2 && user.tasks().contains(7));
    CHECK_THROWS(user.take_task(7), std::invalid_argument);
    CHECK(user.tasks().size() == 2);
}

void test_drop_task() {
    MetaAgent user = user_at(1);
    CHECK_THROWS(user.drop_task(7), std::invalid_argument);
    user.take_task(7);
    user.drop_task(7);
    CHECK(user.tasks().empty());
}

void test_start_edge() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent user = user_at(1);
    user.start_edge(environment, 1);
    CHECK(user.is_moving() && user.position() == 1);
    CHECK_THROWS(user.start_edge(environment, 1), std::logic_error);
    CHECK(user.position() == 1);

    MetaAgent at_two = user_at(2);
    CHECK_THROWS(at_two.start_edge(environment, 1), std::invalid_argument);
    CHECK_THROWS(at_two.start_edge(environment, 3), std::invalid_argument);
    CHECK_THROWS(at_two.start_edge(environment, 99), std::invalid_argument);
    CHECK(!at_two.is_moving());

    MetaAgent nowhere = user_at(42);
    CHECK_THROWS(nowhere.start_edge(environment, 1), std::invalid_argument);
}

void test_arrive() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent user = user_at(1);
    bool not_moving_error = false;
    try {
        user.arrive(environment);
    } catch (const std::invalid_argument&) {
    } catch (const std::logic_error&) {
        not_moving_error = true;
    }
    CHECK(not_moving_error);
    CHECK(user.position() == 1);
    user.start_edge(environment, 1);
    user.arrive(environment);
    CHECK(user.position() == 2 && !user.is_moving());

    MetaAgent lost = user_at(1);
    lost.start_edge(environment, 1);
    CHECK_THROWS(lost.arrive(PhysicalEnvironment{}), std::invalid_argument);
    CHECK(lost.is_moving() && lost.position() == 1);
}

void test_merge() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent car = car_at(2);
    car.merge(environment, user_at(2));
    CHECK(car.members().size() == 1 && car.members()[0].id() == 1);
    CHECK(car.mobility().speed_mps == 20.0);

    MetaAgent second = user_at(2, 4);
    CHECK_THROWS(car.merge(environment, std::move(second)), std::logic_error);
    CHECK(second.id() == 4 && car.members().size() == 1);
    CHECK_THROWS(car.merge(environment, car_at(2)), std::invalid_argument);

    MetaAgent empty_car = car_at(2);
    MetaAgent far = user_at(1);
    CHECK_THROWS(empty_car.merge(environment, std::move(far)), std::logic_error);
    CHECK(far.position() == 1);
    MetaAgent walking = user_at(2);
    walking.start_edge(environment, 2);
    CHECK_THROWS(empty_car.merge(environment, std::move(walking)), std::logic_error);
    CHECK(empty_car.members().empty());

    MetaAgent off_stop = car_at(5);
    CHECK_THROWS(off_stop.merge(environment, user_at(5)), std::logic_error);
    MetaAgent nowhere = car_at(42);
    CHECK_THROWS(nowhere.merge(environment, user_at(42)), std::logic_error);
    MetaAgent moving = car_at(2);
    moving.start_edge(environment, 3);
    CHECK_THROWS(moving.merge(environment, user_at(2)), std::logic_error);
    CHECK(off_stop.members().empty() && nowhere.members().empty() && moving.members().empty());
}

void test_split() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent car = car_at(2);
    car.merge(environment, user_at(2));
    CHECK_THROWS(car.split(environment, 9), std::invalid_argument);
    const MetaAgent user = car.split(environment, 1);
    CHECK(user.id() == 1 && user.position() == 2 && !user.is_moving());
    CHECK(car.members().empty());

    car.merge(environment, user_at(2));
    car.start_edge(environment, 3);
    CHECK_THROWS(car.split(environment, 1), std::logic_error);
    car.arrive(environment);
    car.start_edge(environment, 6);
    car.arrive(environment);
    CHECK_THROWS(car.split(environment, 1), std::logic_error);
    CHECK(car.members().size() == 1);
}

void test_position_reaches_every_member() {
    const PhysicalEnvironment environment = test_environment();
    MetaAgent car = car_at(2);
    car.merge(environment, user_at(2));
    car.start_edge(environment, 3);
    CHECK(car.members()[0].position() == 3 && car.members()[0].is_moving());
    car.arrive(environment);
    CHECK(car.members()[0].position() == 3 && !car.members()[0].is_moving());
}

}  // namespace

int main() {
    RUN(test_constructor);
    RUN(test_can_use);
    RUN(test_can_stop);
    RUN(test_take_task);
    RUN(test_drop_task);
    RUN(test_start_edge);
    RUN(test_arrive);
    RUN(test_merge);
    RUN(test_split);
    RUN(test_position_reaches_every_member);
    return test_report();
}
