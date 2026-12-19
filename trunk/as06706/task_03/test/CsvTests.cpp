#include "CsvLogger.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

std::vector<std::string> readLines(const std::filesystem::path& path) {
    std::vector<std::string> lines;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

std::vector<SimulationRow> sampleRows() {
    return {
        {0, 0.0, 1.0, 0.0, 1.0, 0.0},
        {1, 0.5, 1.0, 0.4, 0.6, 0.4},
        {2, 1.0, 1.0, 0.7, 0.3, 0.3},
    };
}

}  // namespace

TEST(CsvLoggerTests, WritesHeaderAndAllRows) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "task03_csv_test.csv";
    std::filesystem::remove(path);

    ASSERT_TRUE(CsvLogger::write(path.string(), sampleRows()));

    const std::vector<std::string> lines = readLines(path);
    ASSERT_EQ(lines.size(), 4u);
    EXPECT_EQ(lines[0], "step,time,target,output,error,command");
    EXPECT_EQ(lines[1], "0,0,1,0,1,0");
    EXPECT_EQ(lines[2], "1,0.5,1,0.4,0.6,0.4");
    EXPECT_EQ(lines[3], "2,1,1,0.7,0.3,0.3");

    std::filesystem::remove(path);
}

TEST(CsvLoggerTests, WritesOnlyHeaderForEmptyProtocol) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "task03_csv_empty_test.csv";
    std::filesystem::remove(path);

    ASSERT_TRUE(CsvLogger::write(path.string(), {}));

    const std::vector<std::string> lines = readLines(path);
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0], "step,time,target,output,error,command");

    std::filesystem::remove(path);
}

TEST(CsvLoggerTests, ReturnsFalseForDirectoryPath) {
    const std::filesystem::path directory = std::filesystem::temp_directory_path();

    EXPECT_FALSE(CsvLogger::write(directory.string(), sampleRows()));
}

TEST(CsvLoggerTests, PreservesPrecision) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "task03_csv_precision_test.csv";
    std::filesystem::remove(path);

    const std::vector<SimulationRow> rows{
        {0, 0.1234567890123, 1.2345678901234, 0.0000001234567,
         1.2345678766667, -0.0000009876543}
    };

    ASSERT_TRUE(CsvLogger::write(path.string(), rows));

    const std::vector<std::string> lines = readLines(path);
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_NE(lines[1].find("0.123456789012"), std::string::npos);

    std::filesystem::remove(path);
}
