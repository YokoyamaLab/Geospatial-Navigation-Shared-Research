// Entry point of the project: runs tests, data processing and simulations.
//
//   main                          shows the menu, then asks "<category> <action>"
//   main tests structures         runs the action directly
//   main processing osm-to-graph  a processing lists the queries of its folder (data/query/...) and asks one
//   main help                     shows the menu only
//
// To add an action: one line in print_menu() and one `if` in the function of its category.

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include "scripts/GIS/graph_to_physical_environment.hpp"
#include "scripts/GIS/osm_to_graph.hpp"
#include "scripts/choose_file.hpp"

#ifndef PROJECT_BUILD_DIR
#define PROJECT_BUILD_DIR "build"  // set by CMake
#endif
#ifndef PROJECT_BUILD_CONFIG
#define PROJECT_BUILD_CONFIG ""    // set by CMake (Debug, Release, ...)
#endif
#ifndef PROJECT_DATA_DIR
#define PROJECT_DATA_DIR "data"    // set by CMake: the data folder of the repo
#endif

// Runs the CTest tests having the given labels ("" = every test); returns 0 if they pass.
int run_tests(const std::string& labels) {
    std::string command = "ctest --test-dir \"" PROJECT_BUILD_DIR "\" --output-on-failure";
    if (std::string(PROJECT_BUILD_CONFIG) != "") command += " -C " PROJECT_BUILD_CONFIG;
    command += " " + labels;
    std::cout << "> " << command << std::endl;
    return std::system(command.c_str()) == 0 ? 0 : 1;
}

// Runs one test action; returns 0 on success.
int tests(const std::string& action) {
    if (action == "all")                 return run_tests("");
    if (action == "structures")          return run_tests("-L structures");
    if (action == "structures-unit")     return run_tests("-L structures -L unit");
    if (action == "structures-relation") return run_tests("-L structures -L relation");
    if (action == "readers")             return run_tests("-L readers");
    if (action == "savers")              return run_tests("-L savers");
    if (action == "loaders")             return run_tests("-L loaders");
    if (action == "scripts")             return run_tests("-L scripts");
    if (action == "gis")                 return run_tests("-L gis");
    if (action == "gis-unit")            return run_tests("-L gis -L unit");
    if (action == "gis-relation")        return run_tests("-L gis -L relation");
    if (action == "gis-e2e")             return run_tests("-L gis -L e2e");
    std::cout << "Unknown test: " << action << "\n";
    return 2;
}

// Runs one data processing action, after asking its queries among those of data/query/...; returns 0 on success.
int processing(const std::string& action) {
    const std::filesystem::path data = PROJECT_DATA_DIR;
    if (action == "osm-to-graph") {
        const std::filesystem::path query =
            geospatial::choose_file(data / "query" / "osmtograph", "OSM -> Graph query", std::cin, std::cout);
        if (query.empty()) return 2;
        return geospatial::osm_to_graph(data, query) ? 0 : 1;
    }
    if (action == "graph-to-pe") {
        const std::filesystem::path environment = geospatial::choose_file(
            data / "query" / "graphtope", "Graph -> physical environment query", std::cin, std::cout);
        if (environment.empty()) return 2;
        const std::filesystem::path region = geospatial::choose_file(
            data / "query" / "osmtograph", "OSM -> Graph query that made the tiles", std::cin, std::cout);
        if (region.empty()) return 2;
        return geospatial::graph_to_physical_environment(data, region, environment) ? 0 : 1;
    }
    std::cout << "Unknown processing: " << action << "\n";
    return 2;
}

// Runs one simulation; returns 0 on success.
int simulation(const std::string& action) {
    std::cout << "Unknown simulation: " << action << "\n";
    return 2;
}

// Runs `action` of `category`; returns 0 on success.
int run(const std::string& category, const std::string& action) {
    if (category == "tests")      return tests(action);
    if (category == "processing") return processing(action);
    if (category == "simulation") return simulation(action);
    std::cout << "Unknown category: " << category << "\n";
    return 2;
}

// Prints every category and its actions.
void print_menu() {
    std::cout << "\n=== Geospatial Navigation ===\n"
                 "tests        all | structures | structures-unit | structures-relation\n"
                 "             readers | savers | loaders | scripts\n"
                 "             gis | gis-unit | gis-relation | gis-e2e\n"
                 "processing   osm-to-graph (asks a query of data/query/osmtograph)\n"
                 "             graph-to-pe  (asks a query of data/query/graphtope, then of osmtograph)\n"
                 "simulation   (nothing yet)\n";
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "help") {
            print_menu();
            return 0;
        }
        if (argc == 3) return run(argv[1], argv[2]);

        print_menu();
        std::cout << "Type <category> <action>: ";
        std::string category, action;
        std::cin >> category >> action;
        return run(category, action);
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] " << e.what() << "\n";
        return 1;
    }
}
