#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "CsvExporter.h"

namespace {

using namespace tmau::control;

namespace fs = std::filesystem;

class TempDirectory {
public:
    explicit TempDirectory(const std::string& label) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() /
                ("as06805_task_03_" + label + "_" + std::to_string(stamp));
        fs::remove_all(path_);
    }

    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path_, error);
    }

    const fs::path& path() const noexcept { return path_; }

private:
    fs::path path_;
};

std::string readAll(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}

std::vector<std::string> readLines(const fs::path& path) {
    std::ifstream in(path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

SimulationResult makeResult() {
    SimulationResult result;
    Sample first;
    first.index = 1;
    first.time = 1.0;
    first.setpoint = 2.0;
    first.output = 1.0;
    first.control = 0.5;
    first.error = 1.0;
    first.saturated = false;

    Sample second;
    second.index = 2;
    second.time = 2.0;
    second.setpoint = 2.0;
    second.output = 1.8;
    second.control = 10.0;
    second.error = 0.2;
    second.saturated = true;

    result.samples = {first, second};
    result.duration = 2.0;
    result.terminationReason = "fixed_steps";
    return result;
}

TEST(CsvExporterTest, FormatsNumbersWithFixedPrecision) {
    EXPECT_EQ(formatCsvNumber(1.5), "1.500000");
    EXPECT_EQ(formatCsvNumber(-0.25, 2), "-0.25");
    EXPECT_EQ(formatCsvNumber(10.0, 1), "10.0");
}

TEST(CsvExporterTest, WritesSimulationJournalWithHeader) {
    TempDirectory directory("simulation");
    const fs::path file = directory.path() / "nested" / "run.csv";
    writeSimulationCsv(file, makeResult());

    ASSERT_TRUE(fs::exists(file));
    const auto lines = readLines(file);
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0],
              "step,time_s,setpoint,output,control,error,saturated");
    EXPECT_EQ(lines[1], "1,1.000000,2.000000,1.000000,0.500000,1.000000,0");
    EXPECT_EQ(lines[2], "2,2.000000,2.000000,1.800000,10.000000,0.200000,1");
}

TEST(CsvExporterTest, WritesEmptyJournalWithHeaderOnly) {
    TempDirectory directory("empty");
    const fs::path file = directory.path() / "empty.csv";
    writeSimulationCsv(file, SimulationResult{});

    const auto lines = readLines(file);
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0],
              "step,time_s,setpoint,output,control,error,saturated");
}

TEST(CsvExporterTest, WritesSummaryWithAllColumns) {
    TempDirectory directory("summary");
    const fs::path file = directory.path() / "summary.csv";

    SummaryRecord record;
    record.scenario = "linear_sp2";
    record.plant = "linear";
    record.mode = "A";
    record.law = "PID";
    record.setpoint = 2.0;
    record.gains = {0.5, 0.2, 0.02};
    record.sampleCount = 150;
    record.duration = 150.0;
    record.metrics.overshootPercent = 5.5;
    record.metrics.settlingTime = 12.0;
    record.metrics.settled = true;
    record.metrics.steadyStateError = -0.0001;
    record.metrics.iae = 3.25;
    record.metrics.ise = 1.5;
    record.metrics.maxAbsControl = 2.1;
    record.metrics.saturatedSteps = 2;
    record.metrics.finalOutput = 1.9999;
    record.termination = "fixed_steps";
    record.file = "linear_sp2.csv";

    writeSummaryCsv(file, {record});
    const auto lines = readLines(file);
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_NE(lines[0].find("scenario,plant,mode,law,setpoint,kp,ki,kd"),
              std::string::npos);
    EXPECT_NE(lines[0].find("overshoot_pct,settling_time_s,settled"),
              std::string::npos);
    EXPECT_NE(lines[0].find("max_abs_u,saturated_steps,final_output"),
              std::string::npos);
    EXPECT_NE(lines[1].find("linear_sp2,linear,A,PID,2.000000"), std::string::npos);
    EXPECT_NE(lines[1].find("5.500000,12.000000,1,-0.000100"), std::string::npos);
    EXPECT_NE(lines[1].find("150,150.000000"), std::string::npos);
}

TEST(CsvExporterTest, EscapesScenarioFieldsWithSeparators) {
    TempDirectory directory("escape");
    const fs::path file = directory.path() / "summary.csv";

    SummaryRecord record;
    record.scenario = "name, with \"quote\"";
    record.plant = "linear";
    record.mode = "A";
    record.law = "P";
    record.termination = "fixed_steps";
    record.file = "file.csv";

    writeSummaryCsv(file, {record});
    const std::string content = readAll(file);
    EXPECT_NE(content.find("\"name, with \"\"quote\"\"\""), std::string::npos);
}

TEST(CsvExporterTest, CreatesSeveralNestedDirectories) {
    TempDirectory directory("deep");
    const fs::path file = directory.path() / "a" / "b" / "c" / "run.csv";
    writeSimulationCsv(file, makeResult());
    EXPECT_TRUE(fs::exists(file));
}

}  // namespace
