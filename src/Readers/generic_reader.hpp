#ifndef READERS_GENERIC_READER_HPP
#define READERS_GENERIC_READER_HPP

#include <filesystem>
#include <string>

#include <nlohmann/json.hpp>

namespace geospatial {

// Generic class of the readers: opens one settings JSON written by hand and gives its values, typed.
// Every reader inherits from it and adds its own rules. Every error says "file: key: problem".
class GenericReader {
protected:
    // Opens and parses `file`, then checks that its "script" and "version" are the expected ones.
    GenericReader(const std::filesystem::path& file, const std::string& script, int version);

    // Returns the value at `key` as a T (double, bool, std::string, std::vector<std::string>, ...);
    // throws if the key is missing or holds another type.
    template <class T>
    T get(const std::string& key) {
        if (!json_.contains(key)) fail(key, "missing");
        try {
            return json_.at(key).get<T>();
        } catch (const nlohmann::json::type_error& e) {
            fail(key, e.what());
        }
    }

    // Throws the error "file: key: problem".
    [[noreturn]] void fail(const std::string& key, const std::string& problem) const;

    // Throws if the box (degrees) leaves the Earth or is empty: needs min_lat < max_lat and min_lon < max_lon.
    void check_box(double min_lat, double min_lon, double max_lat, double max_lon) const;

private:
    std::filesystem::path file_;
    nlohmann::json json_;
};

}  // namespace geospatial

#endif  // READERS_GENERIC_READER_HPP
