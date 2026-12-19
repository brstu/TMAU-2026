#include "Simulation.h"
#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>

TEST(PIDSimulationTest, FixedModeReturnsRequestedNumberOfSteps) {
    DifferentialModel32 model(0.5);
    PIDController pid(1.0, 0.1, 0.0);
    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 20;
    config.deltaT = 0.1;
    const auto points = runPIDSimulation(model, pid, config);
    EXPECT_EQ(points.size(), 21u);
}

TEST(PIDSimulationTest, OutputMovesTowardSetpoint) {
    DifferentialModel32 model(0.5);
    PIDController pid(1.0, 0.1, 0.0);
    SimulationConfig config;
    config.steps = 100;
    config.setpoint = 1.0;
    config.deltaT = 0.1;
    const auto points = runPIDSimulation(model, pid, config);
    EXPECT_GT(points.back().output, points.front().output);
}

TEST(PIDSimulationTest, ToleranceModeStopsAfterStableError) {
    DifferentialModel32 model(0.5);
    PIDController pid(2.0, 1.0, 0.0);
    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.tolerance = 0.05;
    config.maxSteps = 10000;
    config.stableSteps = 3;
    config.deltaT = 0.1;
    const auto points = runPIDSimulation(model, pid, config);
    EXPECT_LT(points.size(), 10001u);
    EXPECT_LE(std::abs(points.back().error), config.tolerance);
}

TEST(PIDSimulationTest, RejectsInvalidConfiguration) {
    DifferentialModel32 model(0.5);
    PIDController pid(1.0, 0.1, 0.0);
    SimulationConfig config;
    config.deltaT = 0.0;
    EXPECT_THROW(runPIDSimulation(model, pid, config), std::invalid_argument);
}

TEST(PIDSimulationTest, StopsAtMaximumStepCount) {
    DifferentialModel32 model(0.0);
    PIDController pid(1.0, 0.0, 0.0);

    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.maxSteps = 5;

    const auto points = runPIDSimulation(model, pid, config);

    EXPECT_EQ(points.size(), 6u);
    EXPECT_DOUBLE_EQ(points.back().error, 1.0);
}

TEST(PIDSimulationTest, LinearModelCalculation) {
    LinearModel18 model(0.5, 0.2, 0.3, 0.1);

    EXPECT_NEAR(
        model.nextStep(2.0, 1.0, 3.0, 4.0, 0.1),
        2.5,
        1e-9
    );
}

TEST(PIDSimulationTest, NonlinearModelCalculation) {
    NonlinearModel210 model(0.8, 0.2);

    EXPECT_NEAR(
        model.nextStep(0.0, 0.0, 2.0, 0.0, 0.1),
        1.6,
        1e-9
    );
}