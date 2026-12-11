#include <gtest/gtest.h>
#include "../src/CSVExporter.h"
#include <fstream>

TEST(ExportTests, WriteCSV) {
    std::vector<SimStep> data = {{0, 10.0, 10.0, 5.0, 0.0}};
    EXPECT_TRUE(CSVExporter::export_closed_loop("test.csv", data));
    
    std::ifstream f("test.csv");
    std::string line;
    std::getline(f, line); // header
    EXPECT_EQ(line, "step,w,e,u,y");
}