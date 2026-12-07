// Unit tests of src/Readers/generic_reader.cpp: one test per function.

#include "Readers/generic_reader.hpp"
#include "Readers/write_json.hpp"
#include "test_support.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using namespace geospatial;

// A reader for the tests only: opens any JSON and makes the protected functions public.
class TestReader : public GenericReader {
public:
    TestReader(const std::filesystem::path& file, const std::string& script, int version)
        : GenericReader(file, script, version) {}
    using GenericReader::check_box;
    using GenericReader::fail;
    using GenericReader::get;
};

// Writes a test file holding "script": "test", "version": 1 and `fields`.
static std::filesystem::path settings(const std::string& name, const std::string& fields) {
    const std::string text = R"({"script": "test", "version": 1)" + (fields.empty() ? "" : ", " + fields) + "}";
    return write_json("generic_reader_" + name + ".json", text);
}

// Returns the message of the error thrown when opening `file`, or "" if nothing is thrown.
static std::string error_opening(const std::filesystem::path& file) {
    try {
        TestReader(file, "test", 1);
    } catch (const std::runtime_error& e) {
        return e.what();
    }
    return "";
}

// GenericReader(): opens a good file; refuses a missing file (saying so), bad JSON, a list, a missing
// or wrong script, a missing or wrong version.
static void test_constructor() {
    TestReader reader(settings("ok", ""), "test", 1);
    CHECK(error_opening("no_such_file.json").find("cannot open the file") != std::string::npos);
    CHECK_THROWS(TestReader(write_json("generic_reader_bad.json", R"({"script": "test",)"), "test", 1),
                 std::runtime_error);
    CHECK_THROWS(TestReader(write_json("generic_reader_list.json", "[1, 2]"), "test", 1), std::runtime_error);
    CHECK_THROWS(TestReader(write_json("generic_reader_no_script.json", R"({"version": 1})"), "test", 1),
                 std::runtime_error);
    CHECK_THROWS(TestReader(write_json("generic_reader_no_version.json", R"({"script": "test"})"), "test", 1),
                 std::runtime_error);
    CHECK_THROWS(TestReader(settings("ok", ""), "other", 1), std::runtime_error);  // wrong script
    CHECK_THROWS(TestReader(settings("ok", ""), "test", 2), std::runtime_error);   // wrong version
}

// get<T>(): returns a number, a boolean, a text, a list of texts; refuses a missing key and every other type
// (a boolean or a text as a number, a number as a boolean or a text, a text or a mixed list as a list of texts).
static void test_get() {
    TestReader reader(settings("get", R"("size": 40, "half": 7.5, "flag": true, "name": "tokyo",
                                        "tags": ["a=b", "c=d"], "none": [], "mixed": ["a", 1], "text": "40")"),
                      "test", 1);
    CHECK(reader.get<double>("size") == 40);
    CHECK(reader.get<double>("half") == 7.5);
    CHECK(reader.get<bool>("flag") == true);
    CHECK(reader.get<std::string>("name") == "tokyo");
    const std::vector<std::string> tags = reader.get<std::vector<std::string>>("tags");
    CHECK(tags.size() == 2 && tags[0] == "a=b" && tags[1] == "c=d");
    CHECK(reader.get<std::vector<std::string>>("none").empty());

    CHECK_THROWS(reader.get<double>("missing"), std::runtime_error);
    CHECK_THROWS(reader.get<double>("flag"), std::runtime_error);
    CHECK_THROWS(reader.get<double>("text"), std::runtime_error);
    CHECK_THROWS(reader.get<bool>("size"), std::runtime_error);
    CHECK_THROWS(reader.get<std::string>("size"), std::runtime_error);
    CHECK_THROWS(reader.get<std::vector<std::string>>("text"), std::runtime_error);
    CHECK_THROWS(reader.get<std::vector<std::string>>("mixed"), std::runtime_error);
}

// fail(): throws "file: key: problem".
static void test_fail() {
    const std::filesystem::path file = settings("fail", "");
    TestReader reader(file, "test", 1);
    std::string message;
    try {
        reader.fail("size", "must be a number");
    } catch (const std::runtime_error& e) {
        message = e.what();
    }
    CHECK(message == file.string() + ": size: must be a number");
}

// Returns the message thrown by check_box on this box, or "" if nothing is thrown.
static std::string box_error(double min_lat, double min_lon, double max_lat, double max_lon) {
    try {
        TestReader(settings("box", ""), "test", 1).check_box(min_lat, min_lon, max_lat, max_lon);
    } catch (const std::runtime_error& e) {
        return e.what();
    }
    return "";
}

// check_box(): accepts a box and the whole Earth; refuses a latitude past 90, a longitude past 180, and
// min >= max for each axis, naming the key at fault.
static void test_check_box() {
    CHECK(box_error(35.52, 139.56, 35.82, 139.92).empty());
    CHECK(box_error(-90, -180, 90, 180).empty());
    CHECK(box_error(-91, 139.56, 35.82, 139.92).find(": min_lat, max_lat:") != std::string::npos);
    CHECK(box_error(35.52, 139.56, 91, 139.92).find(": min_lat, max_lat:") != std::string::npos);
    CHECK(box_error(35.52, -181, 35.82, 139.92).find(": min_lon, max_lon:") != std::string::npos);
    CHECK(box_error(35.52, 139.56, 35.82, 181).find(": min_lon, max_lon:") != std::string::npos);
    CHECK(box_error(35.82, 139.56, 35.52, 139.92).find(": max_lat:") != std::string::npos);
    CHECK(box_error(35.52, 139.56, 35.52, 139.92).find(": max_lat:") != std::string::npos);  // empty box
    CHECK(box_error(35.52, 139.92, 35.82, 139.56).find(": max_lon:") != std::string::npos);
    CHECK(box_error(35.52, 139.56, 35.82, 139.56).find(": max_lon:") != std::string::npos);  // empty box
}

int main() {
    RUN(test_constructor);
    RUN(test_get);
    RUN(test_fail);
    RUN(test_check_box);
    return test_report();
}
