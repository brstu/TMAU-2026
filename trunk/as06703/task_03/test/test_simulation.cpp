#include "simulation.h"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

    struct ModeCase {
        const char* name;
        SimulationMode mode;
        int fixedSteps;
        double epsilon;
        int maxSteps;
        std::size_t expectedMin;
        std::size_t expectedMax;
    };

    class SimulationModeTest : public testing::TestWithParam<ModeCase> {};

} // namespace

TEST_P(SimulationModeTest, ProducesExpectedNumberOfRows) {
    const ModeCase& c = GetParam();
    Model38 model(0.5, 0.1, 1.0);
    PIDConfig cfg;
    cfg.Kp = 1.0;
    cfg.Ki = 0.5;
    cfg.Kd = 0.0;
    cfg.dt = 0.1;
    cfg.uMin = 0.0;
    cfg.uMax = 10.0;
    PIDController pid(cfg);

    SimulationRequest req;
    req.mode = c.mode;
    req.fixedSteps = c.fixedSteps;
    req.epsilon = c.epsilon;
    req.maxSteps = c.maxSteps;
    req.setpoint = 1.0;
    req.dt = 0.1;
    req.initialY = 0.0;

    const auto rows = runClosedLoop(model, pid, req);
    EXPECT_GE(rows.size(), c.expectedMin);
    EXPECT_LE(rows.size(), c.expectedMax);
}

INSTANTIATE_TEST_SUITE_P(
    Modes,
    SimulationModeTest,
    testing::Values(
        ModeCase{ "Fixed20", SimulationMode::FixedSteps, 20, 0.0, 20, 21, 21 },
        ModeCase{ "UntilError", SimulationMode::UntilError, 0, 0.01, 5000, 2, 5001 }
    ),
    [](const testing::TestParamInfo<ModeCase>& info) {
        return info.param.name;
    }
);

TEST(SimulationTest, ModeUntilErrorReachesTolerance) {
    Model38 model(0.5, 0.1, 1.0);
    PIDConfig cfg{ 2.0, 2.0, 0.0, 0.1, 0.0, 10.0 };
    PIDController pid(cfg);

    SimulationRequest req;
    req.mode = SimulationMode::UntilError;
    req.epsilon = 0.01;
    req.maxSteps = 5000;
    req.setpoint = 1.0;
    req.dt = 0.1;
    req.initialY = 0.0;

    const auto rows = runClosedLoop(model, pid, req);
    ASSERT_GE(rows.size(), 2u);
    EXPECT_LE(std::fabs(rows.back().error), req.epsilon);
}

TEST(SimulationTest, SavesCsv) {
    const auto path = std::filesystem::temp_directory_path() / "variant4_task03.csv";
    std::vector<SimulationRecord> rows{
        { 0, 0.0, 1.0, 1.0, 0.5, 0.0 },
        { 1, 0.1, 1.0, 0.4, 0.8, 0.6 }
    };

    ASSERT_TRUE(saveCsv(rows, path.string()));

    std::ifstream f(path, std::ios::binary);
    ASSERT_TRUE(f.is_open());
    const std::string content((std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>());
    f.close();
    std::error_code ec;
    std::filesystem::remove(path, ec);

    EXPECT_NE(content.find("step,time,setpoint,error,control,output"), std::string::npos);
    EXPECT_NE(content.find("0,0,1,1,0.5,0"), std::string::npos);
}