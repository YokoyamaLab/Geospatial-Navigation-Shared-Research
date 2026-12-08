#include <algorithm>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "project_path.hpp"
#include "scripts/choose_file.hpp"
#include "scripts/script.hpp"

using namespace geospatial;

bool run_python(const Path& file) {
    const std::string command = PYTHON_COMMAND " \"" + inside_project(file).string() + "\"";
    return std::system(command.c_str()) == 0;
}

std::vector<Script> find_scripts() {
    std::vector<Script> scripts = cpp_scripts();
    for (const auto& entry : std::filesystem::recursive_directory_iterator(PROJECT_SCRIPTS_DIR)) {
        const Path file = entry.path();
        if (file.extension() == ".py")
            scripts.push_back({file.stem().string(), {}, [file](const auto&, const auto&) { return run_python(file); }});
    }
    std::sort(scripts.begin(), scripts.end(), [](const Script& a, const Script& b) { return a.name < b.name; });
    return scripts;
}

void print_menu() {
    const std::vector<Script> scripts = find_scripts();
    std::cout << "\n=== Geospatial Navigation ===\n";
    for (std::size_t i = 0; i < scripts.size(); ++i) std::cout << "  " << i + 1 << ". " << scripts[i].name << "\n";
    std::cout << "  0. Leave\nNumber: " << std::flush;
}

bool run_script(const Script& script) {
    const Path data = PROJECT_DATA_DIR;
    std::vector<Path> queries;
    for (const std::string& folder : script.query_folders) {
        const Path query = choose_file(data / "query" / folder, "Query", std::cin, std::cout);
        if (query.empty()) return false;
        queries.push_back(query);
    }
    return script.run(data, queries);
}

bool run_choice(const std::string& number_or_name) {
    try {
        const std::vector<Script> scripts = find_scripts();
        for (std::size_t i = 0; i < scripts.size(); ++i)
            if (number_or_name == std::to_string(i + 1) || number_or_name == scripts[i].name)
                return run_script(scripts[i]);
        std::cout << "Unknown script: " << number_or_name << "\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
    }
    return false;
}

int main(int argc, char** argv) {
    if (argc > 1) {
        static std::stringstream answers;  // "main tests all": "all" is read as if it were typed
        for (int i = 2; i < argc; ++i) answers << argv[i] << " ";
        if (argc > 2) std::cin.rdbuf(answers.rdbuf());
        return run_choice(argv[1]) ? 0 : 1;
    }

    std::string choice;
    print_menu();
    while (std::cin >> choice && choice != "0") {
        run_choice(choice);
        print_menu();
    }
    return 0;
}
