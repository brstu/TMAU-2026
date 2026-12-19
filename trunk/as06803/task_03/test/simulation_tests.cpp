#include "Simulation.h"
#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>
#include <limits>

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

TEST(SetpointScheduleTest, HoldsInitialValue) {
    const SetpointSchedule plan(0.5);
    EXPECT_DOUBLE_EQ(plan.at(400), 0.5);
    EXPECT_EQ(plan.lastChange(), 0);
}

TEST(SetpointScheduleTest, AppliesChangesInTimeOrder) {
    SetpointSchedule plan(1.0);
    plan.addChange(10, -1.0);
    plan.addChange(3, 2.0);
    EXPECT_DOUBLE_EQ(plan.at(2), 1.0);
    EXPECT_DOUBLE_EQ(plan.at(3), 2.0);
    EXPECT_DOUBLE_EQ(plan.at(9), 2.0);
    EXPECT_DOUBLE_EQ(plan.at(10), -1.0);
    EXPECT_EQ(plan.lastChange(), 10);
}

TEST(SetpointScheduleTest, RejectsDuplicateWithoutOverwrite) {
    SetpointSchedule plan(0.0);
    plan.addChange(4, 1.0);
    EXPECT_THROW(plan.addChange(4, 2.0), std::invalid_argument);
    EXPECT_DOUBLE_EQ(plan.at(4), 1.0);
}

TEST(SetpointScheduleTest, RejectsInvalidTime) {
    SetpointSchedule plan(0.0);
    EXPECT_THROW(plan.at(-1), std::invalid_argument);
    EXPECT_THROW(plan.addChange(0, 1.0), std::invalid_argument);
}

TEST(SetpointScheduleTest, RejectsNonFiniteTargets) {
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(SetpointSchedule{inf}, std::invalid_argument);
    SetpointSchedule plan(0.0);
    EXPECT_THROW(plan.addChange(1, inf), std::invalid_argument);
}

TEST(ToleranceMonitorTest, IncludesBothBoundaries) {
    ToleranceMonitor monitor(0.1, 2);
    EXPECT_FALSE(monitor.observe(-0.1));
    EXPECT_TRUE(monitor.observe(0.1));
    EXPECT_TRUE(monitor.observe(0.0));
}

TEST(ToleranceMonitorTest, RestartsAfterMiss) {
    ToleranceMonitor monitor(0.1, 2);
    EXPECT_FALSE(monitor.observe(0.0));
    EXPECT_FALSE(monitor.observe(-0.2));
    EXPECT_FALSE(monitor.observe(0.0));
    EXPECT_TRUE(monitor.observe(0.0));
}

TEST(ToleranceMonitorTest, NonFiniteErrorInterruptsSequence) {
    ToleranceMonitor monitor(0.1, 1);
    EXPECT_TRUE(monitor.observe(0.0));
    EXPECT_FALSE(monitor.observe(std::numeric_limits<double>::quiet_NaN()));
}

TEST(ToleranceMonitorTest, RejectsInvalidSettings) {
    EXPECT_THROW(ToleranceMonitor(0.0, 1), std::invalid_argument);
    EXPECT_THROW(ToleranceMonitor(0.1, 0), std::invalid_argument);
}

TEST(ScheduledSimulationTest, KeepsIntegralBetweenTargets) {
    const DifferentialModel32 model(0.0);
    PIDController controller(0.0, 1.0, 0.0);
    SimulationConfig config;
    config.steps = 2;
    config.deltaT = 1.0;
    SetpointSchedule plan(1.0);
    plan.addChange(2, 2.0);
    const auto trace = runPIDSimulation(model, controller, config, plan);
    ASSERT_EQ(trace.size(), 3u);
    EXPECT_DOUBLE_EQ(trace[1].control, 1.0);
    EXPECT_DOUBLE_EQ(trace[2].control, 3.0);
    EXPECT_DOUBLE_EQ(trace[2].error, 2.0);
}

TEST(ScheduledSimulationTest, WaitsForFinalTargetBeforeStopping) {
    const DifferentialModel32 model(0.0);
    PIDController controller(1.0, 0.0, 0.0);
    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.stableSteps = 2;
    config.maxSteps = 10;
    SetpointSchedule plan(0.0);
    plan.addChange(4, 1.0);
    plan.addChange(7, 0.0);
    const auto trace = runPIDSimulation(model, controller, config, plan);
    ASSERT_EQ(trace.size(), 9u);
    EXPECT_EQ(trace.back().tau, 8);
    EXPECT_DOUBLE_EQ(trace[4].setpoint, 1.0);
}

TEST(ScheduledSimulationTest, RejectsChangesBeyondHorizon) {
    const DifferentialModel32 model(0.5);
    PIDController controller(1.0, 0.0, 0.0);
    SimulationConfig config;
    SetpointSchedule plan(1.0);
    plan.addChange(config.steps + 1, 2.0);
    EXPECT_THROW(runPIDSimulation(model, controller, config, plan), std::invalid_argument);
}
