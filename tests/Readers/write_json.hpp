#ifndef TESTS_READERS_WRITE_JSON_HPP
#define TESTS_READERS_WRITE_JSON_HPP

#include <filesystem>
#include <fstream>
#include <string>

// Writes `text` into the temporary file `name` and returns its path (tests only, never in data/).
inline std::filesystem::path write_json(const std::string& name, const std::string& text) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::ofstream(path) << text;
    return path;
}

#endif  // TESTS_READERS_WRITE_JSON_HPP
