#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "app.hpp"

namespace {

std::filesystem::path tempDir(const std::string& name) {
    return std::filesystem::temp_directory_path() / ("task03_app_" + name);
}

}  // namespace


TEST(App, ModeAPrintsTableAndSavesCsv) {
    const auto dir = tempDir("a");
    // model 1, default coefficients (4), g = 10, default gains (3), default limits (2), mode A, n = 5
    std::istringstream in("1\n\n\n\n\n10\n\n\n\n\n\n1\n5\n");
    std::ostringstream out;

    EXPECT_EQ(runApp(in, out, dir), 0);

    EXPECT_NE(out.str().find("tau"), std::string::npos);
    int lines = 0;
    {
        std::ifstream csv(dir / "results.csv");
        for (std::string line; std::getline(csv, line);) {
            ++lines;
        }
    }   // the file must be closed before deletion (Windows)
    EXPECT_EQ(lines, 1 + 6);   // header + rows tau = 0..5
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}

TEST(App, ModeBReportsReachedTolerance) {
    const auto dir = tempDir("b");
    // model 2, default coefficients (2), g = 10, default gains, default limits, mode B, epsilon = 0.1
    std::istringstream in("2\n\n\n10\n\n\n\n\n\n2\n0.1\n");
    std::ostringstream out;

    EXPECT_EQ(runApp(in, out, dir), 0);

    EXPECT_NE(out.str().find("Достигнуто"), std::string::npos);
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}

TEST(App, ModeBReportsFailure) {
    const auto dir = tempDir("fail");
    // model 2, g = 10, u_max = 1 (not enough for g = 10), mode B
    std::istringstream in("2\n\n\n10\n\n\n\n\n1\n2\n0.01\n");
    std::ostringstream out;

    EXPECT_EQ(runApp(in, out, dir), 0);

    EXPECT_NE(out.str().find("не достигнута"), std::string::npos);
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}

TEST(App, ReturnsErrorIfCsvCannotBeSaved) {
    const auto blocker = tempDir("blocked");
    std::ofstream(blocker) << "file";
    std::istringstream in("3\n\n\n\n10\n\n\n\n\n\n1\n3\n");
    std::ostringstream out;

    EXPECT_EQ(runApp(in, out, blocker), 1);

    EXPECT_NE(out.str().find("Не удалось сохранить"), std::string::npos);
    std::error_code ignored;
    std::filesystem::remove(blocker, ignored);
}

TEST(App, InvalidMenuInputIsRepeated) {
    const auto dir = tempDir("menu");
    std::istringstream in("9\nabc\n3\n\n\n\n10\n\n\n\n\n\n1\n3\n");
    std::ostringstream out;

    EXPECT_EQ(runApp(in, out, dir), 0);

    EXPECT_NE(out.str().find("Введите число от 1 до 3"), std::string::npos);
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}
