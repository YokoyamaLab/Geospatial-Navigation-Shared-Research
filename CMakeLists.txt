cmake_minimum_required(VERSION 3.20)  # 3.20: ctest --test-dir, used by main
project(GeospatialNavigation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Structures: graph ---------------------------------------------------------------
add_library(graph src/Structures/graph.cpp)
target_include_directories(graph PUBLIC ${CMAKE_SOURCE_DIR}/src)

# ---- main: launches tests, data processing and simulations (see main.cpp) -----------
add_executable(main main.cpp)
target_compile_definitions(main PRIVATE
    PROJECT_BUILD_DIR="${CMAKE_BINARY_DIR}"
    PROJECT_BUILD_CONFIG="$<CONFIG>")

# ---- Tests of graph.cpp --------------------------------------------------------------
# One executable per test file. Labels choose what to run, e.g. ctest -L structures -L unit
enable_testing()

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
