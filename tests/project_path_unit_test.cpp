// Unit test of src/project_path.hpp, on a small project in the test folder.

#include "project_path.hpp"
#include "test_support.hpp"

#include <cstdlib>
#include <fstream>
#include <string>

using namespace geospatial;

static bool refused(const std::filesystem::path& path, const std::filesystem::path& root) {
    try {
        inside_project(path, root);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// Links the folder `link` to `target`; on Windows a junction, which needs no administrator.
static void link_folder(std::filesystem::path link, std::filesystem::path target) {
#ifdef _WIN32
    const std::string command = "mklink /J \"" + link.make_preferred().string() + "\" \"" + target.make_preferred().string() + "\" >nul";
    CHECK(std::system(command.c_str()) == 0);
#else
    std::filesystem::create_directory_symlink(target, link);
#endif
}

static std::filesystem::path small_project() {
    const std::filesystem::path folder = test_folder() / "project_path_test";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder / "project" / "data");
    std::filesystem::create_directories(folder / "project-other");
    std::ofstream(folder / "project" / "data" / "a.json") << "{}";
    std::ofstream(folder / "project-other" / "b.json") << "{}";
    return folder;
}

// inside_project(): accepts the root, a file, a file not written yet and a ".." staying inside.
static void test_accepts() {
    const std::filesystem::path root = small_project() / "project";
    const std::filesystem::path real = std::filesystem::canonical(root);
    CHECK(inside_project(root, root) == real);
    CHECK(inside_project(root / "data" / "a.json", root) == real / "data" / "a.json");
    CHECK(inside_project(root / "new" / "b.json", root) == real / "new" / "b.json");
    CHECK(inside_project(root / "data" / ".." / "data" / "a.json", root) == real / "data" / "a.json");
    CHECK(inside_project(PROJECT_ROOT_DIR "/main.cpp") == std::filesystem::canonical(PROJECT_ROOT_DIR "/main.cpp"));
}

// inside_project(): refuses a parent, a ".." going out, a folder whose name starts as the root, a network path.
static void test_refuses() {
    const std::filesystem::path folder = small_project();
    const std::filesystem::path root = folder / "project";
    CHECK(refused(folder, root));
    CHECK(refused(root / ".." / "project-other" / "b.json", root));
    CHECK(refused(root / "new" / ".." / ".." / "b.json", root));
    CHECK(refused(folder / "project-other" / "b.json", root));
    CHECK(refused(std::filesystem::path(PROJECT_ROOT_DIR).root_path(), PROJECT_ROOT_DIR));
#ifdef _WIN32
    CHECK(refused("//server/share/a.json", root));
#endif
}

// inside_project(): follows a link staying inside; refuses a link going out, even to a folder that no longer exists.
static void test_links() {
    const std::filesystem::path folder = small_project();
    const std::filesystem::path root = folder / "project";
    link_folder(root / "in", root / "data");
    link_folder(root / "out", folder / "project-other");
    CHECK(inside_project(root / "in" / "a.json", root) == std::filesystem::canonical(root) / "data" / "a.json");
    CHECK(refused(root / "out" / "b.json", root));
    CHECK(refused(root / "out" / "new.json", root));
    std::filesystem::remove_all(folder / "project-other");
    CHECK(refused(root / "out", root));
    CHECK(refused(root / "out" / "new.json", root));
    std::filesystem::remove_all(folder);
}

int main() {
    RUN(test_accepts);
    RUN(test_refuses);
    RUN(test_links);
    return test_report();
}
