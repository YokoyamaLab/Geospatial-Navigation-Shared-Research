cmake_minimum_required(VERSION 3.20)  # 3.20: ctest --test-dir, used by main
project(GeospatialNavigation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Structures: graph ---------------------------------------------------------------
add_library(graph src/Structures/graph.cpp)
target_include_directories(graph PUBLIC ${CMAKE_SOURCE_DIR}/src)

# ---- Readers: read the settings JSON of the scripts -----------------------------------
# Needs nlohmann/json, e.g. with vcpkg: vcpkg install nlohmann-json:x64-windows
find_package(nlohmann_json CONFIG REQUIRED)
add_library(readers
    src/Readers/generic_reader.cpp
    src/Readers/geospatial_region_reader.cpp
    src/Readers/physical_environment_reader.cpp)
target_include_directories(readers PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(readers PUBLIC nlohmann_json::nlohmann_json)

# ---- main: launches tests, data processing and simulations (see main.cpp) -----------
add_executable(main main.cpp)
target_compile_definitions(main PRIVATE
    PROJECT_BUILD_DIR="${CMAKE_BINARY_DIR}"
    PROJECT_BUILD_CONFIG="$<CONFIG>")

# ---- Tests ---------------------------------------------------------------------------
# One executable per test file. Labels choose what to run, e.g. ctest -L structures -L unit
enable_testing()

# Tests of graph.cpp
add_executable(graph_unit_test tests/Structures/graph/graph_unit_test.cpp)
target_include_directories(graph_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(graph_unit_test PRIVATE graph)
add_test(NAME graph_unit_test COMMAND graph_unit_test)
set_tests_properties(graph_unit_test PROPERTIES LABELS "structures;unit")

add_executable(graph_relation_test tests/Structures/graph/graph_relation_test.cpp)
target_include_directories(graph_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(graph_relation_test PRIVATE graph)
add_test(NAME graph_relation_test COMMAND graph_relation_test)
set_tests_properties(graph_relation_test PROPERTIES LABELS "structures;relation")

# Tests of the readers
add_executable(generic_reader_unit_test tests/Readers/generic_reader/generic_reader_unit_test.cpp)
target_include_directories(generic_reader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(generic_reader_unit_test PRIVATE readers)
add_test(NAME generic_reader_unit_test COMMAND generic_reader_unit_test)
set_tests_properties(generic_reader_unit_test PROPERTIES LABELS "readers;unit")

add_executable(geospatial_region_reader_unit_test tests/Readers/geospatial_region_reader/geospatial_region_reader_unit_test.cpp)
target_include_directories(geospatial_region_reader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(geospatial_region_reader_unit_test PRIVATE readers)
add_test(NAME geospatial_region_reader_unit_test COMMAND geospatial_region_reader_unit_test)
set_tests_properties(geospatial_region_reader_unit_test PROPERTIES LABELS "readers;unit")

add_executable(physical_environment_reader_unit_test tests/Readers/physical_environment_reader/physical_environment_reader_unit_test.cpp)
target_include_directories(physical_environment_reader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_reader_unit_test PRIVATE readers)
add_test(NAME physical_environment_reader_unit_test COMMAND physical_environment_reader_unit_test)
set_tests_properties(physical_environment_reader_unit_test PROPERTIES LABELS "readers;unit")
