#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "CsvWriter.h"

TEST(CsvWriter, ProducesHeaderAndRows) {
    const std::vector<Sample> samples{{0, 1.0, 0.5}, {1, 0.0, 0.25}};
    const std::string csv = CsvWriter::toCsv(samples);

    EXPECT_EQ(csv,
              "tau;u;y\n"
              "0;1;0.5\n"
              "1;0;0.25\n");
}

TEST(CsvWriter, EmptyTableStillHasHeader) {
    const std::string csv = CsvWriter::toCsv({});
    EXPECT_EQ(csv, "tau;u;y\n");
}

TEST(CsvWriter, WritesFileWithBomAndReadsBack) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "as06808_task02_test.csv";
    const std::vector<Sample> samples{{0, 1.0, 2.0}, {1, 3.0, 4.0}};

    ASSERT_TRUE(CsvWriter::write(path.string(), samples));

    std::ifstream file(path, std::ios::binary);
    ASSERT_TRUE(file.is_open());

    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string content = buffer.str();

    EXPECT_EQ(content.substr(0, 3), "\xEF\xBB\xBF");
    EXPECT_NE(content.find("tau;u;y"), std::string::npos);
    EXPECT_NE(content.find("0;1;2"), std::string::npos);
    EXPECT_NE(content.find("1;3;4"), std::string::npos);

    file.close();
    std::filesystem::remove(path);
}

TEST(CsvWriter, ReturnsFalseForUnwritablePath) {
    EXPECT_FALSE(CsvWriter::write("no_such_directory/result.csv", {}));
}
