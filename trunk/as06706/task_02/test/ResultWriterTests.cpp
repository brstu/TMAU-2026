#include "ResultWriter.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

SimulationResult sampleResult() {
    SimulationResult result;
    result.input = {1.0, 0.5};
    result.output = {0.0, 1.0, 0.3};
    return result;
}

std::vector<std::string> readLines(const std::filesystem::path& path) {
    std::vector<std::string> lines;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

}  // namespace

TEST(ResultWriterTests, PrintsHeaderAndRows) {
    const SimulationResult result = sampleResult();
    std::ostringstream output;

    ResultWriter::printTable(output, result);

    const std::string text = output.str();
    EXPECT_NE(text.find("Шаг t+1"), std::string::npos);
    EXPECT_NE(text.find("Вход u(t)"), std::string::npos);
    EXPECT_NE(text.find("Выход y(t+1)"), std::string::npos);
    EXPECT_NE(text.find("1.000000"), std::string::npos);
    EXPECT_NE(text.find("0.300000"), std::string::npos);
}

TEST(ResultWriterTests, WritesCsvWithMetadata) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "task02_result_writer_test.csv";
    std::filesystem::remove(path);

    ASSERT_TRUE(ResultWriter::writeCsv(path.string(), sampleResult(), "Model 1.2", "Ступень"));

    const std::vector<std::string> lines = readLines(path);
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0], "step,input_u,output_y,model_name,signal_name");
    EXPECT_EQ(lines[1], "1,1,1,Model 1.2,Ступень");
    EXPECT_EQ(lines[2], "2,0.5,0.3,Model 1.2,Ступень");

    std::filesystem::remove(path);
}

TEST(ResultWriterTests, WritesOnlyHeaderForEmptyResult) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "task02_result_writer_empty_test.csv";
    std::filesystem::remove(path);

    const SimulationResult empty;
    ASSERT_TRUE(ResultWriter::writeCsv(path.string(), empty, "Model 1.2", "Ступень"));

    const std::vector<std::string> lines = readLines(path);
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0], "step,input_u,output_y,model_name,signal_name");

    std::filesystem::remove(path);
}

TEST(ResultWriterTests, ReturnsFalseForDirectoryPath) {
    const std::filesystem::path directory = std::filesystem::temp_directory_path();

    EXPECT_FALSE(ResultWriter::writeCsv(directory.string(), sampleResult(), "Model 1.2", "Ступень"));
}

