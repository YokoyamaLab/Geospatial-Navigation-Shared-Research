#ifndef TEST_SUPPORT_HPP
#define TEST_SUPPORT_HPP

#include <filesystem>
#include <iostream>

// Minimal test helpers shared by every test executable (no external framework).

// Returns the folder of the files written by the tests, inside the project.
inline std::filesystem::path test_folder() {
    const std::filesystem::path folder = PROJECT_ROOT_DIR "/build/test_files";
    std::filesystem::create_directories(folder);
    return folder;
}

// Returns the number of failed checks so far.
inline int& test_failures() {
    static int count = 0;
    return count;
}

// Records a failure (file:line + condition) when cond is false; the test goes on.
#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            ++test_failures();                                                         \
            std::cerr << __FILE__ << ":" << __LINE__ << "  CHECK failed: " #cond "\n"; \
        }                                                                              \
    } while (0)

// Records a failure when expr does not throw an exception of type Exc.
#define CHECK_THROWS(expr, Exc)                                                          \
    do {                                                                                 \
        bool thrown_ = false;                                                            \
        try {                                                                            \
            (void)(expr);                                                                \
        } catch (const Exc&) {                                                           \
            thrown_ = true;                                                              \
        }                                                                                \
        if (!thrown_) {                                                                  \
            ++test_failures();                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << "  no " #Exc " from: " #expr "\n"; \
        }                                                                                \
    } while (0)

// Runs one test function and prints its name.
#define RUN(test_fn)                         \
    do {                                     \
        std::cout << "[run] " #test_fn "\n"; \
        test_fn();                           \
    } while (0)

// Prints the result and returns the process exit code (0 = all checks passed).
inline int test_report() {
    if (test_failures() == 0) {
        std::cout << "[ok] all checks passed\n";
        return 0;
    }
    std::cout << "[fail] " << test_failures() << " check(s) failed\n";
    return 1;
}

#endif  // TEST_SUPPORT_HPP
