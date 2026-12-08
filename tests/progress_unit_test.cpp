// Unit test of src/progress.hpp, on what it prints.

#include "progress.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace geospatial;

static std::string printed(const std::function<void()>& work) {
    std::ostringstream out;
    std::streambuf* console = std::cout.rdbuf(out.rdbuf());
    work();
    std::cout.rdbuf(console);
    return out.str();
}

static bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// show(), next(): 0 to 100 % on one line, printed only when the percentage changes, then one line "done".
static void test_one_bar() {
    const std::string text = printed([] {
        Progress bar("Load", 1000);
        for (int i = 0; i < 1000; ++i) bar.next();
    });
    CHECK(has(text, "\rLoad [--------------------] 0%") && has(text, "\rLoad [##########----------] 50%"));
    CHECK(has(text, "\rLoad [####################] 100%") && has(text, "\rLoad: done "));
    CHECK(std::count(text.begin(), text.end(), '\r') == 102);  // 0 to 100, then done
    CHECK(std::count(text.begin(), text.end(), '\n') == 1 && text.back() == '\n');
    CHECK(has(printed([] { Progress bar("Read", 90'000'000'000); bar.show(45'000'000'000); }), "] 50%"));
}

// Progress(): a bar inside another one shares its line, and only the first one ends with "done".
static void test_bar_in_a_bar() {
    const std::string text = printed([] {
        Progress zones("Zones", 2);
        for (int i = 0; i < 2; ++i) {
            { Progress tiles("Save", 1); tiles.next(); }
            zones.next();
        }
    });
    CHECK(has(text, "\rZones 0% > Save [####################] 100%") && has(text, "\rZones 50% > Save ["));
    CHECK(!has(text, "Save: done") && has(text, "\rZones: done "));
    CHECK(std::count(text.begin(), text.end(), '\n') == 1);
}

// ~Progress(): nothing to do is done; an error or an early end is "stopped", and the next bar starts on its own line.
static void test_ends() {
    CHECK(has(printed([] { Progress bar("Empty", 0); }), "\rEmpty: done "));
    const std::string text = printed([] {
        try {
            Progress bar("Read", 10);
            Progress inside("Part", 10);
            throw std::runtime_error("broken");
        } catch (const std::runtime_error&) {
        }
        Progress bar("After", 1);
        bar.next();
    });
    CHECK(has(text, "\rRead: stopped ") && has(text, "\rAfter [") && has(text, "\rAfter: done "));
}

// A long name is cut: the line never goes past 79 characters.
static void test_long_name() {
    const std::string text = printed([] { Progress bar(std::string(200, 'x'), 1); });
    CHECK(text == "\r" + std::string(79, 'x') + "\r" + std::string(79, 'x') + "\n");
}

int main() {
    RUN(test_one_bar);
    RUN(test_bar_in_a_bar);
    RUN(test_ends);
    RUN(test_long_name);
    return test_report();
}
