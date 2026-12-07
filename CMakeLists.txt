cmake_minimum_required(VERSION 3.20)  # 3.20: ctest --test-dir, used by main
project(GeospatialNavigation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Libraries -----------------------------------------------------------------------
# On Windows, with vcpkg:
#   vcpkg install nlohmann-json:x64-windows libosmium:x64-windows
#   cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/libs/vcpkg/scripts/buildsystems/vcpkg.cmake
find_package(nlohmann_json CONFIG REQUIRED)                      # Readers, Savers, Loaders: JSON
find_path(OSMIUM_INCLUDE_DIR osmium/version.hpp REQUIRED)        # GIS: libosmium (headers only)
find_path(PROTOZERO_INCLUDE_DIR protozero/version.hpp REQUIRED)  # GIS: used by libosmium for .pbf
find_package(ZLIB REQUIRED)                                      # GIS: .pbf and .gz files
find_package(BZip2 REQUIRED)                                     # GIS: .bz2 files
find_package(EXPAT REQUIRED)                                     # GIS: .osm files (XML)
find_package(Threads REQUIRED)                                   # GIS: libosmium reads in a thread

# ---- Structures: graph ---------------------------------------------------------------
add_library(graph src/Structures/graph.cpp)
target_include_directories(graph PUBLIC ${CMAKE_SOURCE_DIR}/src)

# ---- Structures: physical environment (built from the graph) --------------------------
add_library(physical_environment src/Structures/physical_environment.cpp)
target_link_libraries(physical_environment PUBLIC graph)

# ---- GIS: translators (source data -> graph) -----------------------------------------
add_library(gis src/GIS/osm_translator.cpp)
target_include_directories(gis PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_include_directories(gis SYSTEM PUBLIC ${OSMIUM_INCLUDE_DIR} ${PROTOZERO_INCLUDE_DIR})
target_link_libraries(gis PUBLIC graph ZLIB::ZLIB BZip2::BZip2 EXPAT::EXPAT Threads::Threads)
if(MSVC)
    # As libosmium's own build does: keeps windows.h from defining min and max.
    target_compile_definitions(gis PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---- Readers: read the settings JSON of the scripts -----------------------------------
add_library(readers
    src/Readers/generic_reader.cpp
    src/Readers/geospatial_region_reader.cpp
    src/Readers/physical_environment_reader.cpp)
target_include_directories(readers PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(readers PUBLIC nlohmann_json::nlohmann_json)

# ---- GIS: physical environment translator (graph + settings -> physical environment) -----
add_library(physical_environment_translator src/GIS/physical_environment_translator.cpp)
target_link_libraries(physical_environment_translator PUBLIC graph physical_environment readers)

# ---- Savers: write the structures into data/ -------------------------------------------
add_library(savers
    src/Savers/generic_saver.cpp
    src/Savers/region_saver.cpp)
target_include_directories(savers PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(savers PUBLIC graph readers)

# ---- Loaders: read the structures back from data/ --------------------------------------
add_library(loaders
    src/Loaders/generic_loader.cpp
    src/Loaders/region_loader.cpp)
target_include_directories(loaders PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(loaders PUBLIC graph readers)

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

# Tests of the OSM translator; its test files are in tests/GIS/osm_translator/fixtures
set(OSM_FIXTURES "${CMAKE_SOURCE_DIR}/tests/GIS/osm_translator/fixtures")

add_executable(osm_translator_unit_test tests/GIS/osm_translator/osm_translator_unit_test.cpp)
target_include_directories(osm_translator_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(osm_translator_unit_test PRIVATE gis)
target_compile_definitions(osm_translator_unit_test PRIVATE TEST_FIXTURES_DIR="${OSM_FIXTURES}")
add_test(NAME osm_translator_unit_test COMMAND osm_translator_unit_test)
set_tests_properties(osm_translator_unit_test PROPERTIES LABELS "gis;unit")

add_executable(osm_translator_relation_test tests/GIS/osm_translator/osm_translator_relation_test.cpp)
target_include_directories(osm_translator_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(osm_translator_relation_test PRIVATE gis)
target_compile_definitions(osm_translator_relation_test PRIVATE TEST_FIXTURES_DIR="${OSM_FIXTURES}")
add_test(NAME osm_translator_relation_test COMMAND osm_translator_relation_test)
set_tests_properties(osm_translator_relation_test PROPERTIES LABELS "gis;relation")

add_executable(osm_translator_e2e_test tests/GIS/osm_translator/osm_translator_e2e_test.cpp)
target_include_directories(osm_translator_e2e_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(osm_translator_e2e_test PRIVATE gis)
target_compile_definitions(osm_translator_e2e_test PRIVATE TEST_FIXTURES_DIR="${OSM_FIXTURES}")
add_test(NAME osm_translator_e2e_test COMMAND osm_translator_e2e_test)
set_tests_properties(osm_translator_e2e_test PROPERTIES LABELS "gis;e2e")

# Tests of the readers
add_executable(generic_reader_unit_test tests/Readers/generic_reader_unit_test.cpp)
target_include_directories(generic_reader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(generic_reader_unit_test PRIVATE readers)
add_test(NAME generic_reader_unit_test COMMAND generic_reader_unit_test)
set_tests_properties(generic_reader_unit_test PROPERTIES LABELS "readers;unit")

add_executable(geospatial_region_reader_unit_test tests/Readers/geospatial_region_reader_unit_test.cpp)
target_include_directories(geospatial_region_reader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(geospatial_region_reader_unit_test PRIVATE readers)
add_test(NAME geospatial_region_reader_unit_test COMMAND geospatial_region_reader_unit_test)
set_tests_properties(geospatial_region_reader_unit_test PROPERTIES LABELS "readers;unit")

add_executable(physical_environment_reader_unit_test tests/Readers/physical_environment_reader_unit_test.cpp)
target_include_directories(physical_environment_reader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_reader_unit_test PRIVATE readers)
add_test(NAME physical_environment_reader_unit_test COMMAND physical_environment_reader_unit_test)
set_tests_properties(physical_environment_reader_unit_test PROPERTIES LABELS "readers;unit")

# Tests of the savers
add_executable(region_saver_unit_test tests/Savers/region_saver_unit_test.cpp)
target_include_directories(region_saver_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(region_saver_unit_test PRIVATE savers)
add_test(NAME region_saver_unit_test COMMAND region_saver_unit_test)
set_tests_properties(region_saver_unit_test PROPERTIES LABELS "savers;unit")

# Tests of the loaders
add_executable(region_loader_unit_test tests/Loaders/region_loader_unit_test.cpp)
target_include_directories(region_loader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(region_loader_unit_test PRIVATE loaders)
add_test(NAME region_loader_unit_test COMMAND region_loader_unit_test)
set_tests_properties(region_loader_unit_test PROPERTIES LABELS "loaders;unit")

add_executable(region_loader_relation_test tests/Loaders/region_loader_relation_test.cpp)
target_include_directories(region_loader_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(region_loader_relation_test PRIVATE loaders savers)
add_test(NAME region_loader_relation_test COMMAND region_loader_relation_test)
set_tests_properties(region_loader_relation_test PROPERTIES LABELS "loaders;relation")

# Tests of physical_environment.cpp
add_executable(physical_environment_unit_test tests/Structures/physical_environment/physical_environment_unit_test.cpp)
target_include_directories(physical_environment_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_unit_test PRIVATE physical_environment)
add_test(NAME physical_environment_unit_test COMMAND physical_environment_unit_test)
set_tests_properties(physical_environment_unit_test PROPERTIES LABELS "structures;unit")

add_executable(physical_environment_relation_test tests/Structures/physical_environment/physical_environment_relation_test.cpp)
target_include_directories(physical_environment_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_relation_test PRIVATE physical_environment)
add_test(NAME physical_environment_relation_test COMMAND physical_environment_relation_test)
set_tests_properties(physical_environment_relation_test PROPERTIES LABELS "structures;relation")

# Tests of the physical environment translator; their test graph is tests/GIS/physical_environment_translator/pe_test_graph.hpp

add_executable(physical_environment_translator_unit_test tests/GIS/physical_environment_translator/physical_environment_translator_unit_test.cpp)
target_include_directories(physical_environment_translator_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_translator_unit_test PRIVATE physical_environment_translator)
add_test(NAME physical_environment_translator_unit_test COMMAND physical_environment_translator_unit_test)
set_tests_properties(physical_environment_translator_unit_test PROPERTIES LABELS "gis;unit")

add_executable(physical_environment_translator_relation_test tests/GIS/physical_environment_translator/physical_environment_translator_relation_test.cpp)
target_include_directories(physical_environment_translator_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_translator_relation_test PRIVATE physical_environment_translator)
add_test(NAME physical_environment_translator_relation_test COMMAND physical_environment_translator_relation_test)
set_tests_properties(physical_environment_translator_relation_test PROPERTIES LABELS "gis;relation")

add_executable(physical_environment_translator_e2e_test tests/GIS/physical_environment_translator/physical_environment_translator_e2e_test.cpp)
target_include_directories(physical_environment_translator_e2e_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_translator_e2e_test PRIVATE physical_environment_translator)
add_test(NAME physical_environment_translator_e2e_test COMMAND physical_environment_translator_e2e_test)
set_tests_properties(physical_environment_translator_e2e_test PROPERTIES LABELS "gis;e2e")
