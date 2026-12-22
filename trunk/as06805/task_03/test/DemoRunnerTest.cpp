#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "DemoRunner.h"

namespace {

using namespace tmau::control;

namespace fs = std::filesystem;

class TempDirectory {
public:
    explicit TempDirectory(const std::string& label) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() /
                ("as06805_task_03_demo_" + label + "_" + std::to_string(stamp));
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

std::size_t countLines(const fs::path& path) {
    std::ifstream in(path);
    std::size_t lines = 0;
    std::string line;
    while (std::getline(in, line)) {
        ++lines;
    }
    return lines;
}

TEST(DemoRunnerTest, BuildsAllScenariosWithoutDuplicateNames) {
    const std::vector<DemoScenario> scenarios = buildDemoScenarios();
    ASSERT_EQ(scenarios.size(), 57u);

    std::set<std::string> names;
    bool hasModeB = false;
    bool hasP = false;
    bool hasPi = false;
    bool hasPid = false;
    std::set<PlantKind> plants;

    for (const DemoScenario& scenario : scenarios) {
        EXPECT_TRUE(names.insert(scenario.name).second) << scenario.name;
        EXPECT_FALSE(scenario.name.empty());
        EXPECT_GT(scenario.setpoint, 0.0);
        EXPECT_GT(scenario.sampleTime, 0.0);
        EXPECT_LT(scenario.uMin, scenario.uMax);
        plants.insert(scenario.plant);
        hasModeB = hasModeB || scenario.mode == SimulationMode::UntilSettled;
        hasP = hasP || scenario.law == ControllerLaw::P;
        hasPi = hasPi || scenario.law == ControllerLaw::PI;
        hasPid = hasPid || scenario.law == ControllerLaw::PID;
    }

    EXPECT_EQ(plants.size(), 3u);
    EXPECT_TRUE(hasModeB);
    EXPECT_TRUE(hasP);
    EXPECT_TRUE(hasPi);
    EXPECT_TRUE(hasPid);
}

TEST(DemoRunnerTest, ScenarioSampleTimesFollowPlantDefaults) {
    for (const DemoScenario& scenario : buildDemoScenarios()) {
        const PlantDefaults& defaults = defaultsFor(scenario.plant);
        EXPECT_DOUBLE_EQ(scenario.sampleTime, defaults.sampleTime)
            << scenario.name;
    }
}

TEST(DemoRunnerTest, WritesJournalsAndSummary) {
    TempDirectory directory("all");
    DemoRunner runner(directory.path());
    std::ostringstream log;
    const std::vector<SummaryRecord> records = runner.run(log);

    const std::vector<DemoScenario> scenarios = buildDemoScenarios();
    ASSERT_EQ(records.size(), scenarios.size());

    for (std::size_t i = 0; i < records.size(); ++i) {
        EXPECT_EQ(records[i].scenario, scenarios[i].name);
        EXPECT_GT(records[i].sampleCount, 0);
        EXPECT_GT(records[i].duration, 0.0);
        EXPECT_TRUE(std::isfinite(records[i].metrics.finalOutput));
        EXPECT_TRUE(std::isfinite(records[i].metrics.iae));
        const fs::path file = directory.path() / records[i].file;
        EXPECT_TRUE(fs::exists(file)) << file.string();
        EXPECT_GT(countLines(file), 1u);
    }

    const fs::path summary = directory.path() / "summary.csv";
    ASSERT_TRUE(fs::exists(summary));
    EXPECT_EQ(countLines(summary), scenarios.size() + 1);
    EXPECT_NE(log.str().find("Сводная таблица"), std::string::npos);
}

TEST(DemoRunnerTest, ModeBScenariosStopByTolerance) {
    TempDirectory directory("mode_b");
    DemoRunner runner(directory.path());
    std::ostringstream log;
    const std::vector<SummaryRecord> records = runner.run(log);

    int modeBCount = 0;
    for (const SummaryRecord& record : records) {
        if (record.mode == "B") {
            ++modeBCount;
            EXPECT_TRUE(record.stoppedByTolerance) << record.scenario;
            EXPECT_EQ(record.termination, "tolerance_reached");
            EXPECT_LT(record.sampleCount, 3000);
        }
    }
    EXPECT_EQ(modeBCount, 3);
}

}  // namespace
