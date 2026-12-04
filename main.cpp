// Entry point of the project: runs tests, data processing and simulations.
//
//   main                          shows the menu, then asks "<category> <action>"
//   main tests structures         runs the action directly
//   main help                     shows the menu only
//
// To add an action: one line in print_menu() and one `if` in the function of its category.

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#ifndef PROJECT_BUILD_DIR
#define PROJECT_BUILD_DIR "build"  // set by CMake
#endif
#ifndef PROJECT_BUILD_CONFIG
#define PROJECT_BUILD_CONFIG ""    // set by CMake (Debug, Release, ...)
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
    if (action == "gis")                 return run_tests("-L gis");
    if (action == "gis-unit")            return run_tests("-L gis -L unit");
    if (action == "gis-relation")        return run_tests("-L gis -L relation");
    if (action == "gis-e2e")             return run_tests("-L gis -L e2e");
    std::cout << "Unknown test: " << action << "\n";
    return 2;
}

// Runs one data processing action; returns 0 on success.
int processing(const std::string& action) {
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
                 "tests        all | structures | structures-unit | structures-relation | readers\n"
                 "             gis | gis-unit | gis-relation | gis-e2e\n"
                 "processing   (nothing yet)\n"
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
