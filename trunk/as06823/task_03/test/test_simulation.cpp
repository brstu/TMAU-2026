#include <gtest/gtest.h>

#include "Simulation.h"

#include <cmath>
#include <limits>
#include <memory>

/**
 * @brief Создаёт тестовую систему на основе Model 3.10.
 */
static Simulation createTestSimulation(
    double kp = 1.0,
    double ki = 0.0,
    double kd = 0.0
) {
    PIDConfig pid;

    pid.kp = kp;
    pid.ki = ki;
    pid.kd = kd;
    pid.dt = 0.1;

    pid.minOutput = -100.0;
    pid.maxOutput = 100.0;

    Model310Config plantConfig{
        1.0,
        0.0,
        0.1
    };

    return Simulation(
        std::make_unique<Model310>(plantConfig),
        pid
    );
}

TEST(SimulationTest, ExecutesFixedNumberOfSteps) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.setpoint = 1.0;
    config.steps = 5;

    const auto result = simulation.run(config);

    EXPECT_EQ(result.stepsExecuted(), 5);
    EXPECT_EQ(result.points.size(), 6);

    EXPECT_EQ(
        result.stopReason,
        SimulationStopReason::FixedStepCountReached
    );
}

TEST(SimulationTest, SavesInitialPoint) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.setpoint = 20.0;
    config.initialTemperature = 5.0;
    config.steps = 0;

    const auto result = simulation.run(config);

    ASSERT_EQ(result.points.size(), 1);

    EXPECT_DOUBLE_EQ(result.points[0].temperature, 5.0);
    EXPECT_DOUBLE_EQ(result.points[0].setpoint, 20.0);
    EXPECT_DOUBLE_EQ(result.points[0].error, 15.0);
    EXPECT_DOUBLE_EQ(result.points[0].openLoopTemperature, 5.0);
}

TEST(SimulationTest, CalculatesTimeUsingControllerTimeStep) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 3;

    const auto result = simulation.run(config);

    ASSERT_EQ(result.points.size(), 4);

    EXPECT_NEAR(result.points[0].time, 0.0, 1e-12);
    EXPECT_NEAR(result.points[1].time, 0.1, 1e-12);
    EXPECT_NEAR(result.points[2].time, 0.2, 1e-12);
    EXPECT_NEAR(result.points[3].time, 0.3, 1e-12);
}

TEST(SimulationTest, StoresDisturbanceAndOpenLoopTemperature) {
    PIDConfig pid;
    pid.kp = 0.0;
    pid.ki = 0.0;
    pid.kd = 0.0;
    pid.dt = 0.1;

    auto plant = std::make_unique<Model310>(
        Model310Config{0.0, 0.0, 0.1}
    );

    Simulation simulation(std::move(plant), pid);

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 1;
    config.disturbance = 5.0;
    config.openLoopControl = 1.0;

    const auto result = simulation.run(config);

    ASSERT_EQ(result.points.size(), 2);

    EXPECT_DOUBLE_EQ(result.points[1].disturbance, 5.0);
    EXPECT_NEAR(result.points[1].temperature, 0.5, 1e-10);
    EXPECT_NEAR(result.points[1].openLoopTemperature, 0.6, 1e-10);
}

/**
 * @brief Параметризованная проверка числа шагов.
 */
class SimulationStepCountTest
    : public ::testing::TestWithParam<std::size_t> {
};

TEST_P(SimulationStepCountTest, ExecutesRequestedStepCount) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = GetParam();

    const auto result = simulation.run(config);

    EXPECT_EQ(result.stepsExecuted(), GetParam());
    EXPECT_EQ(result.points.size(), GetParam() + 1);
}

INSTANTIATE_TEST_SUITE_P(
    DifferentStepCounts,
    SimulationStepCountTest,
    ::testing::Values(
        0u,
        1u,
        5u,
        10u,
        50u
    )
);

TEST(SimulationToleranceTest, StopsWhenToleranceIsReached) {
    auto simulation = createTestSimulation(
        0.0,
        0.5,
        0.0
    );

    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.setpoint = 1.0;
    config.initialTemperature = 0.0;
    config.tolerance = 0.05;
    config.maxSteps = 500;
    config.settlingSamples = 3;

    const auto result = simulation.run(config);

    EXPECT_TRUE(result.reachedTolerance());

    EXPECT_LE(
        std::abs(result.lastPoint().error),
        config.tolerance
    );

    EXPECT_LE(
        result.stepsExecuted(),
        config.maxSteps
    );
}

TEST(SimulationToleranceTest, StopsAtMaximumStepCount) {
    PIDConfig pid;
    pid.kp = 0.0;
    pid.ki = 0.0;
    pid.kd = 0.0;
    pid.dt = 0.1;

    auto plant = std::make_unique<Model310>(
        Model310Config{0.0, 0.0, 0.1}
    );

    Simulation simulation(std::move(plant), pid);

    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.setpoint = 10.0;
    config.tolerance = 0.01;
    config.maxSteps = 4;
    config.settlingSamples = 2;

    const auto result = simulation.run(config);

    EXPECT_FALSE(result.reachedTolerance());

    EXPECT_EQ(
        result.stopReason,
        SimulationStopReason::MaximumStepsReached
    );

    EXPECT_EQ(result.stepsExecuted(), 4);
}

TEST(SimulationTest, ResetsBothObjectsBeforeEachRun) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.initialTemperature = 0.0;
    config.setpoint = 1.0;
    config.steps = 2;

    const auto first = simulation.run(config);
    const auto second = simulation.run(config);

    ASSERT_EQ(first.points.size(), 3);
    ASSERT_EQ(second.points.size(), 3);

    EXPECT_DOUBLE_EQ(
        first.points[1].temperature,
        second.points[1].temperature
    );

    EXPECT_DOUBLE_EQ(
        first.points[1].openLoopTemperature,
        second.points[1].openLoopTemperature
    );
}

TEST(SimulationValidationTest, RejectsZeroTolerance) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.tolerance = 0.0;

    EXPECT_THROW(
        simulation.run(config),
        std::invalid_argument
    );
}

TEST(SimulationValidationTest, RejectsZeroMaximumSteps) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    config.tolerance = 0.01;
    config.maxSteps = 0;

    EXPECT_THROW(
        simulation.run(config),
        std::invalid_argument
    );
}

TEST(SimulationValidationTest, RejectsNonFiniteSetpoint) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.setpoint = std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        simulation.run(config),
        std::invalid_argument
    );
}

TEST(SimulationValidationTest, RejectsNonFiniteOpenLoopControl) {
    auto simulation = createTestSimulation();

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.openLoopControl =
        std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(
        simulation.run(config),
        std::invalid_argument
    );
}