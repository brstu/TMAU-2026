/**
 * @file test_writer.cpp
 * @brief Тесты табличного вывода и экспорта в CSV.
 */
#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "ResultWriter.h"

namespace {

    std::vector<LoopSample> sampleTable(int rows) {
        std::vector<LoopSample> out;
        for (int i = 0; i < rows; ++i) {
            LoopSample s;
            s.k = i;
            s.t = 0.5 * i;
            s.w = 20.0;
            s.y = 2.0 * i;
            s.e = s.w - s.y;
            s.u = 0.25;
            out.push_back(s);
        }
        return out;
    }

    int countLines(const std::string& text) {
        return static_cast<int>(std::count(text.begin(), text.end(), '\n'));
    }

    TEST(CsvTest, HeaderAndRows) {
        std::ostringstream out;
        writeCsv(out, sampleTable(2));
        EXPECT_EQ(out.str(), "k,t,w,y,e,u\n0,0,20,0,20,0.25\n1,0.5,20,2,18,0.25\n");
    }

    TEST(CsvTest, FileIsCreatedWithDirectories) {
        // относительный путь: файл создаётся в рабочем каталоге теста (папка сборки)
        const std::string root = "as06714_csv_test";
        const std::string file = root + "/nested/out.csv";
        std::error_code ec;
        std::filesystem::remove_all(root, ec);

        ASSERT_TRUE(writeCsvFile(file, sampleTable(3))) << "cannot write " << file;
        std::string header;
        {
            std::ifstream in(file);
            ASSERT_TRUE(in.is_open()) << "cannot open " << file;
            std::getline(in, header);
        }
        if (!header.empty() && header.back() == '\r') {
            header.pop_back();
        }
        EXPECT_EQ(header, "k,t,w,y,e,u");
        std::filesystem::remove_all(root, ec);
    }

    TEST(CsvTest, UnwritablePathFails) {
        const std::string dir = "as06714_csv_dir";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        // путь указывает на каталог, файл открыть нельзя
        EXPECT_FALSE(writeCsvFile(dir, sampleTable(1)));
        std::filesystem::remove_all(dir, ec);
    }

    TEST(TableTest, FixedWidthColumns) {
        std::ostringstream out;
        printTable(out, sampleTable(3));
        const std::string text = out.str();
        // линия, заголовок, линия, 3 строки, линия
        EXPECT_EQ(countLines(text), 7);
        EXPECT_NE(text.find("     k |        t |"), std::string::npos);
        EXPECT_NE(text.find("     2 |   1.0000 |   20.0000 |     4.0000 |    16.0000 |     0.2500"),
                  std::string::npos);
    }

    TEST(TableTest, LongTableIsCut) {
        std::ostringstream out;
        printTable(out, sampleTable(100), 10);
        const std::string text = out.str();
        // 9 первых строк, "...", последняя строка + 4 служебные
        EXPECT_EQ(countLines(text), 9 + 1 + 1 + 4);
        EXPECT_NE(text.find("..."), std::string::npos);
        EXPECT_NE(text.find("    99 |"), std::string::npos);
        EXPECT_EQ(text.find("    50 |"), std::string::npos);
    }

    TEST(TableTest, StreamFormatIsRestored) {
        std::ostringstream out;
        out.precision(3);
        printTable(out, sampleTable(1));
        EXPECT_EQ(out.precision(), 3);
        EXPECT_FALSE(out.flags() & std::ios::fixed);
    }

    TEST(MetricsPrintTest, NotAvailableValues) {
        QualityMetrics m;
        std::ostringstream out;
        printMetrics(out, m);
        EXPECT_NE(out.str().find("rise time = n/a"), std::string::npos);
        EXPECT_NE(out.str().find("settling time (2%) = n/a"), std::string::npos);

        m.riseTime = 1.5;
        m.settlingTime = 3.0;
        m.overshoot = 12.5;
        std::ostringstream out2;
        printMetrics(out2, m);
        EXPECT_NE(out2.str().find("overshoot = 12.500 %"), std::string::npos);
        EXPECT_NE(out2.str().find("settling time (2%) = 3.000"), std::string::npos);
    }

} // namespace
