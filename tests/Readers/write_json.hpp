#ifndef TESTS_READERS_WRITE_JSON_HPP
#define TESTS_READERS_WRITE_JSON_HPP

#include <filesystem>
#include <fstream>
#include <string>

#include "test_support.hpp"

// Writes `text` into the test file `name` and returns its path (tests only, never in data/).
inline std::filesystem::path write_json(const std::string& name, const std::string& text) {
    const std::filesystem::path path = test_folder() / name;
    std::ofstream(path) << text;
    return path;
}

#endif  // TESTS_READERS_WRITE_JSON_HPP
