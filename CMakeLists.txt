cmake_minimum_required(VERSION 3.20)  # 3.20: ctest --test-dir, used by main
project(GeospatialNavigation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}")  # src/project_path.hpp: no file access outside

# ---- Libraries -----------------------------------------------------------------------
# On Windows, with vcpkg:
#   vcpkg install nlohmann-json:x64-windows libosmium:x64-windows
#   cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/libs/vcpkg/scripts/buildsystems/vcpkg.cmake
find_package(nlohmann_json CONFIG REQUIRED)                      # Readers, Savers, Loaders: JSON
find_path(OSMIUM_INCLUDE_DIR osmium/version.hpp REQUIRED)        # GIS: libosmium (headers only)
find_path(PROTOZERO_INCLUDE_DIR protozero/version.hpp REQUIRED)  # GIS: used by libosmium for .pbf
find_package(ZLIB REQUIRED)                                      # GIS: .pbf and .gz files; Savers, Loaders: .json.gz
find_package(BZip2 REQUIRED)                                     # GIS: .bz2 files
find_package(EXPAT REQUIRED)                                     # GIS: .osm files (XML)
find_package(Threads REQUIRED)                                   # GIS: libosmium reads in a thread

# ---- Structures: graph ---------------------------------------------------------------
add_library(graph src/Structures/graph.cpp)
target_include_directories(graph PUBLIC ${CMAKE_SOURCE_DIR}/src)

# ---- Structures: physical environment (built from the graph) --------------------------
add_library(physical_environment src/Structures/physical_environment.cpp)
target_link_libraries(physical_environment PUBLIC graph)

# ---- Structures: meta-agents on the physical environment (task.hpp is data only)
add_library(meta_agent src/Structures/meta_agent.cpp)
target_link_libraries(meta_agent PUBLIC physical_environment)

# ---- GIS: translators (GenericTranslator: OSM -> graph, physical environment -> physical environment)
add_library(gis
    src/GIS/osm_translator.cpp
    src/GIS/environment_selector.cpp)
target_include_directories(gis PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_include_directories(gis SYSTEM PUBLIC ${OSMIUM_INCLUDE_DIR} ${PROTOZERO_INCLUDE_DIR})
target_link_libraries(gis PUBLIC graph physical_environment readers ZLIB::ZLIB BZip2::BZip2 EXPAT::EXPAT Threads::Threads)
if(MSVC)
    # As libosmium's own build does: keeps windows.h from defining min and max.
    target_compile_definitions(gis PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---- Readers: read the queries of the scripts (data/query) ----------------------------
add_library(readers
    src/Readers/generic_reader.cpp
    src/Readers/geospatial_region_reader.cpp
    src/Readers/physical_environment_reader.cpp)
target_include_directories(readers PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(readers PUBLIC nlohmann_json::nlohmann_json)

# ---- Savers: write the structures into data/ -------------------------------------------
add_library(savers
    src/Savers/generic_saver.cpp
    src/Savers/region_saver.cpp
    src/Savers/physical_environment_saver.cpp)
target_include_directories(savers PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(savers PUBLIC graph physical_environment readers ZLIB::ZLIB)

# ---- Loaders: read the structures back from data/ --------------------------------------
add_library(loaders
    src/Loaders/generic_loader.cpp
    src/Loaders/region_loader.cpp
    src/Loaders/physical_environment_loader.cpp)
target_include_directories(loaders PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(loaders PUBLIC graph physical_environment readers ZLIB::ZLIB)

# ---- Scripts: every .cpp of scripts/, found at each build
file(GLOB_RECURSE SCRIPT_FILES CONFIGURE_DEPENDS scripts/*.cpp)
add_library(scripts OBJECT ${SCRIPT_FILES})  # OBJECT: a static library would drop the scripts main does not call by name
target_include_directories(scripts PUBLIC ${CMAKE_SOURCE_DIR})
target_link_libraries(scripts PUBLIC gis readers savers loaders)
target_compile_definitions(scripts PRIVATE
    PROJECT_BUILD_DIR="${CMAKE_BINARY_DIR}"
    PROJECT_BUILD_CONFIG="$<CONFIG>")

# ---- main: lists the scripts of scripts/ and runs the one chosen -----------------------
set(PYTHON_COMMAND "python" CACHE STRING "Command that runs the Python scripts (python, py, ...)")
add_executable(main main.cpp)
target_link_libraries(main PRIVATE scripts)
target_compile_definitions(main PRIVATE
    PROJECT_SCRIPTS_DIR="${CMAKE_SOURCE_DIR}/scripts"
    PROJECT_DATA_DIR="${CMAKE_SOURCE_DIR}/data"
    PYTHON_COMMAND="${PYTHON_COMMAND}")

# ---- Tests ---------------------------------------------------------------------------
# One executable per test file. Labels choose what to run, e.g. ctest -L structures -L unit
enable_testing()

# Tests of project_path.hpp
add_executable(project_path_unit_test tests/project_path_unit_test.cpp)
target_include_directories(project_path_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/tests)
add_test(NAME project_path_unit_test COMMAND project_path_unit_test)
set_tests_properties(project_path_unit_test PROPERTIES LABELS "security;unit")

add_executable(project_path_relation_test tests/project_path_relation_test.cpp)
target_include_directories(project_path_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(project_path_relation_test PRIVATE scripts)
target_compile_definitions(project_path_relation_test PRIVATE TEST_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/GIS/osm_translator/fixtures")
add_test(NAME project_path_relation_test COMMAND project_path_relation_test)
set_tests_properties(project_path_relation_test PROPERTIES LABELS "security;relation")

add_test(NAME tests_script_e2e_test COMMAND main tests "gis&echo")
set_tests_properties(tests_script_e2e_test PROPERTIES LABELS "security;e2e" PASS_REGULAR_EXPRESSION "Not a label: gis&echo")

# Tests of progress.hpp
add_executable(progress_unit_test tests/progress_unit_test.cpp)
target_include_directories(progress_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/tests)
add_test(NAME progress_unit_test COMMAND progress_unit_test)
set_tests_properties(progress_unit_test PROPERTIES LABELS "progress;unit")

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

add_executable(physical_environment_saver_unit_test tests/Savers/physical_environment_saver_unit_test.cpp)
target_include_directories(physical_environment_saver_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_saver_unit_test PRIVATE savers)
add_test(NAME physical_environment_saver_unit_test COMMAND physical_environment_saver_unit_test)
set_tests_properties(physical_environment_saver_unit_test PROPERTIES LABELS "savers;unit")

add_executable(physical_environment_saver_relation_test tests/Savers/physical_environment_saver_relation_test.cpp)
target_include_directories(physical_environment_saver_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_saver_relation_test PRIVATE savers readers)
add_test(NAME physical_environment_saver_relation_test COMMAND physical_environment_saver_relation_test)
set_tests_properties(physical_environment_saver_relation_test PROPERTIES LABELS "savers;relation")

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

add_executable(physical_environment_loader_unit_test tests/Loaders/physical_environment_loader_unit_test.cpp)
target_include_directories(physical_environment_loader_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_loader_unit_test PRIVATE loaders)
add_test(NAME physical_environment_loader_unit_test COMMAND physical_environment_loader_unit_test)
set_tests_properties(physical_environment_loader_unit_test PROPERTIES LABELS "loaders;unit")

add_executable(physical_environment_loader_relation_test tests/Loaders/physical_environment_loader_relation_test.cpp)
target_include_directories(physical_environment_loader_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(physical_environment_loader_relation_test PRIVATE loaders savers)
add_test(NAME physical_environment_loader_relation_test COMMAND physical_environment_loader_relation_test)
set_tests_properties(physical_environment_loader_relation_test PROPERTIES LABELS "loaders;relation")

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

# Tests of meta_agent.cpp
add_executable(meta_agent_unit_test tests/Structures/meta_agent/meta_agent_unit_test.cpp)
target_include_directories(meta_agent_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(meta_agent_unit_test PRIVATE meta_agent)
add_test(NAME meta_agent_unit_test COMMAND meta_agent_unit_test)
set_tests_properties(meta_agent_unit_test PROPERTIES LABELS "structures;unit")

add_executable(meta_agent_relation_test tests/Structures/meta_agent/meta_agent_relation_test.cpp)
target_include_directories(meta_agent_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(meta_agent_relation_test PRIVATE meta_agent)
add_test(NAME meta_agent_relation_test COMMAND meta_agent_relation_test)
set_tests_properties(meta_agent_relation_test PROPERTIES LABELS "structures;relation")

# Tests of the generic translator and of the environment selector
add_executable(generic_translator_unit_test tests/GIS/generic_translator/generic_translator_unit_test.cpp)
target_include_directories(generic_translator_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(generic_translator_unit_test PRIVATE gis)
add_test(NAME generic_translator_unit_test COMMAND generic_translator_unit_test)
set_tests_properties(generic_translator_unit_test PROPERTIES LABELS "gis;unit")

add_executable(environment_selector_unit_test tests/GIS/environment_selector/environment_selector_unit_test.cpp)
target_include_directories(environment_selector_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(environment_selector_unit_test PRIVATE gis)
add_test(NAME environment_selector_unit_test COMMAND environment_selector_unit_test)
set_tests_properties(environment_selector_unit_test PROPERTIES LABELS "gis;unit")

add_executable(environment_selector_relation_test tests/GIS/environment_selector/environment_selector_relation_test.cpp)
target_include_directories(environment_selector_relation_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(environment_selector_relation_test PRIVATE gis)
add_test(NAME environment_selector_relation_test COMMAND environment_selector_relation_test)
set_tests_properties(environment_selector_relation_test PROPERTIES LABELS "gis;relation")

# Tests of the scripts: the choice of a file, then the whole lines on a test data folder (tiny.osm.pbf of the
# OSM translator's fixtures)
add_executable(choose_file_unit_test tests/scripts/choose_file_unit_test.cpp)
target_include_directories(choose_file_unit_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(choose_file_unit_test PRIVATE scripts)
add_test(NAME choose_file_unit_test COMMAND choose_file_unit_test)
set_tests_properties(choose_file_unit_test PROPERTIES LABELS "scripts;unit")

add_executable(osm_to_graph_e2e_test tests/scripts/GIS/osm_to_graph_e2e_test.cpp)
target_include_directories(osm_to_graph_e2e_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(osm_to_graph_e2e_test PRIVATE scripts)
target_compile_definitions(osm_to_graph_e2e_test PRIVATE TEST_FIXTURES_DIR="${OSM_FIXTURES}")
add_test(NAME osm_to_graph_e2e_test COMMAND osm_to_graph_e2e_test)
set_tests_properties(osm_to_graph_e2e_test PROPERTIES LABELS "scripts;e2e")

add_executable(graph_to_physical_environment_e2e_test tests/scripts/GIS/graph_to_physical_environment_e2e_test.cpp)
target_include_directories(graph_to_physical_environment_e2e_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(graph_to_physical_environment_e2e_test PRIVATE scripts)
target_compile_definitions(graph_to_physical_environment_e2e_test PRIVATE TEST_FIXTURES_DIR="${OSM_FIXTURES}")
add_test(NAME graph_to_physical_environment_e2e_test COMMAND graph_to_physical_environment_e2e_test)
set_tests_properties(graph_to_physical_environment_e2e_test PROPERTIES LABELS "scripts;e2e")

# Test of the real tiles of data/regions, run alone: main tests data
add_executable(regions_data_test tests/scripts/GIS/regions_data_test.cpp)
target_include_directories(regions_data_test PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(regions_data_test PRIVATE gis readers)
target_compile_definitions(regions_data_test PRIVATE TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
add_test(NAME regions_data_test COMMAND regions_data_test)
set_tests_properties(regions_data_test PROPERTIES LABELS "data" TIMEOUT 86400)
