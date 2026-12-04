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

# ---- GIS: translation of geospatial data into the graph ------------------------------
# Needs libosmium (headers only) and what it reads .pbf files with: protozero, zlib, bzip2, expat.
find_path(OSMIUM_INCLUDE_DIR osmium/version.hpp REQUIRED)
find_path(PROTOZERO_INCLUDE_DIR protozero/version.hpp REQUIRED)
find_package(ZLIB REQUIRED)
find_package(BZip2 REQUIRED)
find_package(EXPAT REQUIRED)
find_package(Threads REQUIRED)
add_library(gis src/GIS/osm_translator.cpp)
target_compile_definitions(gis PUBLIC $<$<PLATFORM_ID:Windows>:NOMINMAX>)
target_include_directories(gis PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_include_directories(gis SYSTEM PUBLIC ${OSMIUM_INCLUDE_DIR} ${PROTOZERO_INCLUDE_DIR})
target_link_libraries(gis PUBLIC graph ZLIB::ZLIB BZip2::BZip2 EXPAT::EXPAT Threads::Threads)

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

# Tests of GIS: osm_translator
add_executable(osm_translator_unit_test tests/GIS/osm_translator/osm_translator_unit_test.cpp)
target_include_directories(osm_translator_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(osm_translator_unit_test PRIVATE gis)
# One test per function, e.g. ctest -R osm_translator_unit.add_way_edges
foreach(fn to_osm_data haversine_m index_osm_nodes add_osm_node add_osm_way remove_way_edges add_way_edges
           add_osm_relation detach_memberships attach_memberships)
    add_test(NAME osm_translator_unit.${fn} COMMAND osm_translator_unit_test ${fn})
    set_tests_properties(osm_translator_unit.${fn} PROPERTIES LABELS "gis;unit")
endforeach()

add_executable(osm_translator_relation_test tests/GIS/osm_translator/osm_translator_relation_test.cpp)
target_include_directories(osm_translator_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(osm_translator_relation_test PRIVATE gis)
add_test(NAME osm_translator_relation_test COMMAND osm_translator_relation_test)
set_tests_properties(osm_translator_relation_test PROPERTIES LABELS "gis;relation")

add_executable(osm_translator_e2e_test tests/GIS/osm_translator/osm_translator_e2e_test.cpp)
target_include_directories(osm_translator_e2e_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_compile_definitions(osm_translator_e2e_test PRIVATE
    TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/GIS/osm_translator/fixtures")
target_link_libraries(osm_translator_e2e_test PRIVATE gis)
add_test(NAME osm_translator_e2e_test COMMAND osm_translator_e2e_test)
set_tests_properties(osm_translator_e2e_test PROPERTIES LABELS "gis;e2e")
