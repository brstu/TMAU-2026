#include "control_loop.hpp"
#include "recurrent_pid.hpp"
#include "thermal_objects.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

namespace var17_pid {
namespace {

TEST(RecurrentPidSuite, ProportionalModeTracksErrorChanges) {
    RecurrentPidController pid({2.5, 0.0, 0.0, -100.0, 100.0});
    // Шаг 0: e0 = 8 -> u0 = 0 + 2.5*(8 - 0) = 20
    EXPECT_DOUBLE_EQ(pid.update(28.0, 20.0, 0.5), 20.0);
    // Шаг 1: e1 = 4 -> du = 2.5*(4 - 8) = -10 -> u1 = 10
    EXPECT_DOUBLE_EQ(pid.update(28.0, 24.0, 0.5), 10.0);
    EXPECT_DOUBLE_EQ(pid.currentSignal(), 10.0);
}

TEST(RecurrentPidSuite, FullPidAccumulatesIntegralAndDerivative) {
    RecurrentPidController pid({1.0, 0.4, 0.1, -100.0, 100.0});
    // Шаг 0: e0 = 10, dt = 0.5 -> P=10, I=0.4*10*0.5=2.0, D=(0.1/0.5)*10=2.0 -> u0 = 14.0
    EXPECT_NEAR(pid.update(10.0, 0.0, 0.5), 14.0, 1e-12);
    // Шаг 1: e1 = 10, dt = 0.5 -> P=0, I=2.0, D=(0.1/0.5)*(10 - 20 + 0) = -2.0 -> u1 = 14.0
    EXPECT_NEAR(pid.update(10.0, 0.0, 0.5), 14.0, 1e-12);

    pid.clearHistory();
    EXPECT_DOUBLE_EQ(pid.currentSignal(), 0.0);
}

TEST(RecurrentPidSuite, ClampsOutputWithinActuatorBounds) {
    RecurrentPidController pid({12.0, 4.0, 0.0, -20.0, 30.0});
    EXPECT_DOUBLE_EQ(pid.update(100.0, 0.0, 1.0), 30.0);
    EXPECT_DOUBLE_EQ(pid.update(-100.0, 0.0, 1.0), -20.0);
}

TEST(RecurrentPidSuite, ValidatesTuningAndInputs) {
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(RecurrentPidController({inf, 0.0, 0.0, -10.0, 10.0}), ControllerParamError);
    EXPECT_THROW(RecurrentPidController({1.0, 0.0, 0.0, 5.0, 5.0}), ControllerParamError);
    EXPECT_THROW(RecurrentPidController({1.0, 0.0, 0.0, 10.0, -5.0}), ControllerParamError);

    RecurrentPidController pid({1.0, 0.1, 0.0, -10.0, 10.0});
    EXPECT_THROW(pid.update(inf, 0.0, 0.1), ControllerParamError);
    EXPECT_THROW(pid.update(1.0, 0.0, -0.5), ControllerParamError);
}

TEST(ControlLoopSuite, ModeACompletesFixedStepsAndReachesTarget) {
    MultiDelayLinearPlant17 plant(0.85, 0.12, 0.06, 0.02, 20.0);
    RecurrentPidController pid({1.5, 0.45, 0.25, -100.0, 100.0});
    ControlLoopRunner runner(plant, pid);

    LoopSettings settings;
    settings.mode = RunStopMode::FixedStepCount;
    settings.targetValue = 60.0;
    settings.initialOutput = 20.0;
    settings.deltaT = 0.5;
    settings.stepLimit = 80;

    const auto history = runner.simulate(settings);
    ASSERT_EQ(history.size(), 81u);
    EXPECT_EQ(history.front().tau, 0);
    EXPECT_DOUBLE_EQ(history.front().output, 20.0);
    EXPECT_NEAR(history.back().output, 60.0, 0.1);
}

TEST(ControlLoopSuite, ModeBTerminatesWhenErrorStaysInTolerance) {
    QuadraticSinePlant21 plant(0.75, 0.001, 0.25, 0.5, 15.0);
    RecurrentPidController pid({1.1, 0.3, 0.12, -100.0, 100.0});
    ControlLoopRunner runner(plant, pid);

    LoopSettings settings;
    settings.mode = RunStopMode::ErrorBandSettled;
    settings.targetValue = 45.0;
    settings.initialOutput = 15.0;
    settings.deltaT = 1.0;
    settings.stepLimit = 400;
    settings.epsilon = 0.05;
    settings.holdTicks = 3;

    const auto history = runner.simulate(settings);
    EXPECT_LT(history.size(), 401u);
    EXPECT_LE(std::abs(history.back().error), 0.05);
}

TEST(ControlLoopSuite, WritesCsvAndRejectsInvalidSettings) {
    HarmonicDriveEulerPlant35 plant(1.0, 0.0);
    RecurrentPidController pid({1.0, 0.2, 0.0, -5.0, 5.0});
    ControlLoopRunner runner(plant, pid);

    LoopSettings badSettings;
    badSettings.stepLimit = 0;
    EXPECT_THROW(runner.simulate(badSettings), ObjectStateError);

    LoopSettings okSettings;
    okSettings.stepLimit = 4;
    const auto history = runner.simulate(okSettings);

    const std::string csvPath = "var17_test_output.csv";
    ControlLoopRunner::writeCsv(csvPath, history);

    std::ifstream in(csvPath);
    ASSERT_TRUE(in.is_open());
    std::string header;
    std::getline(in, header);
    EXPECT_EQ(header, "tau,t,w,y,e,u");
    in.close();
    std::remove(csvPath.c_str());
}

} // namespace
} // namespace var17_pid
