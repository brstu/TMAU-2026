#include <gtest/gtest.h>
#include <fstream>
#include <vector>
#include "../src/CSVExporter.h"

TEST(ExporterTests, WriteHeaderAndRow) {
    std::vector<SimStep> data;
    SimStep s{};
    s.step = 0;
    s.time = 0.0;
    s.w = 10.0;
    s.e = 10.0;
    s.u = 5.0;
    s.y = 0.0;
    s.disturbance = 0.0;
    data.push_back(s);

    ASSERT_TRUE(CSVExporter::export_closed_loop("test_export.csv", data));

    std::ifstream f("test_export.csv");
    std::string header;
    std::string row;
    std::getline(f, header);
    std::getline(f, row);

    EXPECT_EQ(header, "step,time,w,e,u,y,disturbance");
    EXPECT_EQ(row, "0,0,10,10,5,0,0");
}

TEST(ExporterTests, InvalidPathReturnsFalse) {
    std::vector<SimStep> data;
    EXPECT_FALSE(CSVExporter::export_closed_loop(
        "/nonexistent_directory_xyz/out.csv", data));
}