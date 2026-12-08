#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "scripts/script.hpp"

namespace geospatial {

static bool is_label(const std::string& word) {
    return word.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos;
}

static bool tests() {
    std::string command = "ctest --test-dir \"" PROJECT_BUILD_DIR "\" -C \"" PROJECT_BUILD_CONFIG "\"";
    if (std::system((command + " --print-labels").c_str()) != 0) return false;

    std::cout << "Tests to run (all, gis, gis unit, ...): " << std::flush;
    std::string labels;
    if (!std::getline(std::cin >> std::ws, labels)) return false;

    command += " --output-on-failure --no-tests=error";
    std::istringstream words(labels);
    std::string label;
    while (words >> label) {
        if (!is_label(label)) {  // it would run as a command
            std::cout << "Not a label: " << label << "\n";
            return false;
        }
        command += label == "all" ? " -LE \"^data$\"" : " -L \"^" + label + "$\"";  // data: long, reads the real files
    }
    return std::system(command.c_str()) == 0;
}

static const AddScript added({"tests", {}, [](const auto&, const auto&) { return tests(); }});

}  // namespace geospatial
