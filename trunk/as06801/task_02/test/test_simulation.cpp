// Тесты вывода результатов: таблица и csv-файл.
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Simulation.h"

using ::testing::HasSubstr;

namespace {

TEST(PrintTable, PrintsHeaderAndOneRowPerSample) {
    std::ostringstream out;
    printTable({{0, 1.0, 0.0}, {1, 1.0, 0.5}, {2, 1.0, 0.9}}, out);
    const std::string text = out.str();
    EXPECT_THAT(text, HasSubstr("tau"));
    EXPECT_THAT(text, HasSubstr("0.9"));
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 2 + 3);  // 2 строки шапки + 3 строки данных
}

class CsvFile : public ::testing::Test {
protected:
    static constexpr const char* kPath = "test_tmp_output.csv";
    void TearDown() override { std::remove(kPath); }
};

TEST_F(CsvFile, SavesHeaderAndRows) {
    ASSERT_TRUE(saveCsv({{0, 1.0, 0.0}, {1, 1.0, 0.5}}, kPath));
    std::ifstream in(kPath);
    std::string header;
    std::string row0;
    std::string row1;
    std::getline(in, header);
    std::getline(in, row0);
    std::getline(in, row1);
    EXPECT_EQ(header, "tau,u,y");
    EXPECT_EQ(row0, "0,1,0");
    EXPECT_EQ(row1, "1,1,0.5");
}

TEST_F(CsvFile, ReturnsFalseWhenFileCannotBeWritten) {
    EXPECT_FALSE(saveCsv({{0, 1.0, 0.0}}, "no_such_dir/test_tmp_output.csv"));
}

}  // namespace
