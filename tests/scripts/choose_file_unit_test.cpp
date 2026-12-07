// Unit test of scripts/choose_file.cpp, with the answers typed given as text.

#include "scripts/choose_file.hpp"
#include "test_support.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace geospatial;

// Returns what choose_file gives in `folder` when `typed` is typed; puts what it prints in `printed`.
static std::filesystem::path choose(const std::filesystem::path& folder, const std::string& typed, std::string& printed) {
    std::istringstream in(typed);
    std::ostringstream out;
    const std::filesystem::path chosen = choose_file(folder, "Query", in, out);
    printed = out.str();
    return chosen;
}

// choose_file(): lists the .json files sorted by name, numbered from 1, and returns the one typed; refuses 0, a
// number past the list, a word, nothing typed; says so when the folder is empty or missing.
static void test_choose_file() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "choose_file_test";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder / "sub.json");  // a folder, not a file
    for (const char* name : {"b.json", "a.json", "notes.txt"}) std::ofstream(folder / name) << "{}";

    std::string printed;
    CHECK(choose(folder, "2\n", printed) == folder / "b.json");
    CHECK(printed.find("Query (") == 0);
    CHECK(printed.find("  1. a.json\n  2. b.json\nNumber: ") != std::string::npos);
    CHECK(printed.find("notes.txt") == std::string::npos && printed.find("sub.json") == std::string::npos);
    CHECK(choose(folder, "  1  ", printed) == folder / "a.json");

    for (const char* typed : {"0", "3", "x", "1x", "-1", "99999999999", ""}) {
        CHECK(choose(folder, typed, printed).empty());
        CHECK(printed.find("Not a number of the list") != std::string::npos);
    }

    std::filesystem::create_directories(folder / "empty");
    CHECK(choose(folder / "empty", "1", printed).empty() && printed.find("No file in") == 0);
    CHECK(choose(folder / "missing", "1", printed).empty() && printed.find("No file in") == 0);
}

int main() {
    RUN(test_choose_file);
    return test_report();
}
