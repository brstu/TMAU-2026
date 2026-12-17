#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "CsvLogger.h"

TEST(CsvLogger, ProducesHeaderAndRows) {
    const std::vector<ControlSample> samples{{0, 1.0, 0.5, 1.0, 0.5}};
    const std::string csv = CsvLogger::toCsv(samples);

    EXPECT_EQ(csv,
              "tau;setpoint;y;u;error\n"
              "0;1;0.5;1;0.5\n");
}

TEST(CsvLogger, EmptyProtocolHasHeaderOnly) {
    EXPECT_EQ(CsvLogger::toCsv({}), "tau;setpoint;y;u;error\n");
}

TEST(CsvLogger, SavesFileWithBom) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "as06808_task03_test.csv";
    const std::vector<ControlSample> samples{{0, 1.0, 0.0, 1.0, 1.0}};

    ASSERT_TRUE(CsvLogger::save(path.string(), samples));

    std::ifstream file(path, std::ios::binary);
    ASSERT_TRUE(file.is_open());
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string content = buffer.str();
    file.close();

    EXPECT_EQ(content.substr(0, 3), "\xEF\xBB\xBF");
    EXPECT_NE(content.find("tau;setpoint;y;u;error"), std::string::npos);

    std::filesystem::remove(path);
}

TEST(CsvLogger, FailsForUnwritablePath) {
    EXPECT_FALSE(CsvLogger::save("no_such_directory/result.csv", {}));
}
