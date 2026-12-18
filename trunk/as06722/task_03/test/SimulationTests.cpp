#include "Models.h"
#include "PidController.h"
#include "Simulation.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

TEST(SimulationTests, ModeAProducesExactNumberOfSteps) {
    const Model14Linear model(0.8, 1.0);
    PidController pid(0.8, 0.4, 0.05, 0.5, -10.0, 10.0);
    SimulationConfig config;
    config.mode = StopMode::FixedSteps;
    config.maxSteps = 20;
    config.dt = 0.5;
    config.setpoint = 1.0;

    SimulationSummary summary;
    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config, &summary);

    ASSERT_EQ(rows.size(), 21u);
    EXPECT_EQ(rows.front().step, 0);
    EXPECT_EQ(rows.back().step, 20);
    EXPECT_DOUBLE_EQ(rows.back().time, 10.0);
    EXPECT_EQ(summary.steps, 20);
    EXPECT_DOUBLE_EQ(rows.front().command, 0.0);
}

TEST(SimulationTests, ModeBStopsWhenToleranceIsReached) {
    const Model14Linear model(0.8, 1.0);
    PidController pid(0.8, 0.4, 0.05, 0.5, -10.0, 10.0);
    SimulationConfig config;
    config.mode = StopMode::Tolerance;
    config.maxSteps = 200;
    config.dt = 0.5;
    config.setpoint = 1.0;
    config.epsilon = 0.01;

    SimulationSummary summary;
    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config, &summary);

    ASSERT_FALSE(rows.empty());
    EXPECT_LT(rows.size(), 201u);
    EXPECT_LE(std::abs(rows.back().error), config.epsilon);
    EXPECT_TRUE(summary.settled);
    EXPECT_EQ(summary.steps, rows.back().step);
}

TEST(SimulationTests, ModeBStopsImmediatelyWhenInitialStateIsWithinTolerance) {
    const Model32Differential model(1.0);
    PidController pid(1.0, 0.0, 0.0, 0.5, -10.0, 10.0);
    SimulationConfig config;
    config.mode = StopMode::Tolerance;
    config.maxSteps = 100;
    config.setpoint = 0.0;
    config.epsilon = 0.001;

    SimulationSummary summary;
    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config, &summary);

    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows.front().step, 0);
    EXPECT_TRUE(summary.settled);
}

TEST(SimulationTests, ModeBReportsFailureWhenToleranceIsUnreachable) {
    const Model32Differential model(1.0);
    PidController pid(0.1, 0.0, 0.0, 0.5, -1.0, 1.0);
    SimulationConfig config;
    config.mode = StopMode::Tolerance;
    config.maxSteps = 10;
    config.dt = 0.5;
    config.setpoint = 100.0;
    config.epsilon = 1e-9;

    SimulationSummary summary;
    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config, &summary);

    ASSERT_EQ(rows.size(), 11u);
    EXPECT_FALSE(summary.settled);
    EXPECT_GT(std::abs(rows.back().error), config.epsilon);
}

TEST(SimulationTests, CommandsRespectLimits) {
    const Model28Nonlinear model(1.0, 0.2, 0.1);
    PidController pid(5.0, 1.0, 0.1, 0.5, -0.5, 0.5);
    SimulationConfig config;
    config.maxSteps = 50;
    config.dt = 0.5;
    config.setpoint = 1.0;

    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config);

    for (const SimulationRow& row : rows) {
        EXPECT_GE(row.command, -0.5);
        EXPECT_LE(row.command, 0.5);
    }
}

TEST(SimulationTests, SummaryContainsQualityMetrics) {
    const Model14Linear model(0.8, 1.0);
    PidController pid(0.8, 0.4, 0.05, 0.5, -10.0, 10.0);
    SimulationConfig config;
    config.maxSteps = 100;
    config.dt = 0.5;
    config.setpoint = 1.0;

    SimulationSummary summary;
    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config, &summary);

    EXPECT_GE(summary.overshootPercent, 0.0);
    EXPECT_GT(summary.iae, 0.0);
    EXPECT_GT(summary.ise, 0.0);
    EXPECT_NEAR(summary.finalError, 1.0 - rows.back().output, 1e-12);
}

TEST(SimulationTests, RejectsInvalidConfiguration) {
    const Model14Linear model(0.8, 1.0);
    PidController pid(0.8, 0.4, 0.05, 0.5, -10.0, 10.0);

    SimulationConfig invalidSteps;
    invalidSteps.maxSteps = 0;
    EXPECT_THROW(Simulation::run(model, pid, invalidSteps), std::invalid_argument);

    SimulationConfig invalidDt;
    invalidDt.dt = 0.0;
    EXPECT_THROW(Simulation::run(model, pid, invalidDt), std::invalid_argument);
}

TEST(SimulationTests, RowsContainTargetAndFiniteValues) {
    const Model32Differential model(1.0);
    PidController pid(0.55, 0.25, 0.02, 0.5, -5.0, 5.0);
    SimulationConfig config;
    config.maxSteps = 30;
    config.dt = 0.5;
    config.setpoint = 2.0;

    const std::vector<SimulationRow> rows = Simulation::run(model, pid, config);

    ASSERT_EQ(rows.size(), 31u);
    for (const SimulationRow& row : rows) {
        EXPECT_DOUBLE_EQ(row.target, 2.0);
        EXPECT_TRUE(std::isfinite(row.output));
        EXPECT_TRUE(std::isfinite(row.error));
        EXPECT_TRUE(std::isfinite(row.command));
        EXPECT_DOUBLE_EQ(row.time, row.step * 0.5);
    }
}
