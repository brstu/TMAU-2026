#include <gtest/gtest.h>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include "Application.h"

struct CapturedRun {
    std::vector<std::string> filenames;
    std::vector<std::vector<SimulationPoint>> runs;
    bool writeResult = true;
    int plotResult = 0;
};

static SimulationWriter makeWriter(CapturedRun& captured) {
    return [&captured](const std::string& filename, const std::vector<SimulationPoint>& points) {
        captured.filenames.push_back(filename);
        captured.runs.push_back(points);
        return captured.writeResult;
    };
}

TEST(ApplicationTests, RunsLinearModelAndReportsStability) {
    std::istringstream input("2\n1\n0.8\n-0.2\n0.5\n1\n0\n");
    std::ostringstream output;
    CapturedRun captured;
    const PlotLauncher plot = [&captured](const std::string&) { return captured.plotResult; };
    EXPECT_EQ(runApplication(input, output, makeWriter(captured), plot), 0);
    ASSERT_EQ(captured.filenames.size(), 1U);
    EXPECT_EQ(captured.filenames[0], "result_1.3_step.csv");
    ASSERT_EQ(captured.runs[0].size(), 3U);
    EXPECT_NE(output.str().find("устойчива"), std::string::npos);
}

TEST(ApplicationTests, RunsNonlinearModelWithImpulseSignal) {
    std::istringstream input("1\n2\n0.7\n0.5\n0.2\n2\n0\n");
    std::ostringstream output;
    CapturedRun captured;
    EXPECT_EQ(runApplication(input, output, makeWriter(captured)), 0);
    ASSERT_EQ(captured.filenames.size(), 1U);
    EXPECT_EQ(captured.filenames[0], "result_2.7_impulse.csv");
    EXPECT_DOUBLE_EQ(captured.runs[0][0].u, 1.0);
    EXPECT_DOUBLE_EQ(captured.runs[0][1].u, 0.0);
}

TEST(ApplicationTests, RunsDifferentialModelWithHarmonicSignal) {
    std::istringstream input("1\n3\n0.5\n0.1\n3\n0\n");
    std::ostringstream output;
    CapturedRun captured;
    EXPECT_EQ(runApplication(input, output, makeWriter(captured)), 0);
    ASSERT_EQ(captured.filenames.size(), 1U);
    EXPECT_EQ(captured.filenames[0], "result_3.1_harmonic.csv");
    EXPECT_NEAR(captured.runs[0][1].u, std::sin(1.0), 1e-12);
}

TEST(ApplicationTests, InvalidMenuValuesAreRejectedAndRetried) {
    std::istringstream input("0\n1\n9\n1\n\n\n\n8\n1\n0\n");
    std::ostringstream output;
    CapturedRun captured;
    EXPECT_EQ(runApplication(input, output, makeWriter(captured)), 0);
    EXPECT_EQ(captured.filenames.size(), 1U);
    EXPECT_NE(output.str().find("Ошибка"), std::string::npos);
}

TEST(ApplicationTests, ReportsWriterAndPlotFailures) {
    std::istringstream input("1\n1\n\n\n\n1\n0\n");
    std::ostringstream output;
    CapturedRun captured;
    captured.writeResult = false;
    captured.plotResult = 1;
    const PlotLauncher plot = [&captured](const std::string&) { return captured.plotResult; };
    EXPECT_EQ(runApplication(input, output, makeWriter(captured), plot), 0);
    EXPECT_NE(output.str().find("Не удалось записать файл"), std::string::npos);
    EXPECT_NE(output.str().find("plot.py не запустился"), std::string::npos);
}

TEST(ApplicationTests, HandlesEndOfInputGracefully) {
    std::istringstream input;
    std::ostringstream output;
    CapturedRun captured;
    EXPECT_EQ(runApplication(input, output, makeWriter(captured)), 0);
    EXPECT_NE(output.str().find("Ввод завершён"), std::string::npos);
}

TEST(ApplicationTests, CsvWriterCreatesExpectedContent) {
    const std::string path = "application_test_output.csv";
    const std::vector<SimulationPoint> points{{0, 0.0, 1.0, 0.0}, {1, 1.0, 1.0, 0.5}};
    ASSERT_TRUE(writeSimulationCsv(path, points));
    std::ifstream file(path);
    ASSERT_TRUE(file.good());
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("k;t;u;y"), std::string::npos);
    EXPECT_NE(content.find("1;1;1;0.5"), std::string::npos);
    file.close();
    std::remove(path.c_str());
}


TEST(ApplicationTests, ReportsMissingWriter) {
    std::istringstream input("1\n1\n\n\n\n1\n0\n");
    std::ostringstream output;
    EXPECT_EQ(runApplication(input, output, SimulationWriter{}), 0);
    EXPECT_NE(output.str().find("Не удалось записать файл"), std::string::npos);
}

TEST(ApplicationTests, CsvWriterReturnsFalseForUnavailableDirectory) {
    const std::vector<SimulationPoint> points{{0, 0.0, 0.0, 0.0}};
    EXPECT_FALSE(writeSimulationCsv("missing_test_directory/output.csv", points));
}
