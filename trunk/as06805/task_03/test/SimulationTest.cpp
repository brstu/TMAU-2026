#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

#include "PlantFactory.h"
#include "Simulation.h"

namespace {

using namespace tmau::control;

SimulationConfig makeConfig(PlantKind kind,
                            double setpoint,
                            double sampleTime,
                            SimulationMode mode = SimulationMode::FixedSteps) {
    const PlantDefaults& defaults = defaultsFor(kind);
    SimulationConfig config;
    config.plant = kind;
    config.mode = mode;
    config.controller.gains = defaults.gains;
    config.controller.sampleTime = sampleTime;
    config.controller.limits = {0.0, 10.0};
    config.setpoint = setpoint;
    config.steps = 200;
    config.epsilon = 0.01;
    config.settleHold = 5;
    config.maxSteps = 4000;
    return config;
}

ClosedLoopSimulator makeSimulator(PlantKind kind, const SimulationConfig& config) {
    return ClosedLoopSimulator(createPlant(kind, config.controller.sampleTime), config);
}

TEST(SimulationTest, FixedStepsProducesRequestedSamples) {
    const SimulationConfig config = makeConfig(
        PlantKind::LinearSecondOrder, 2.0, 1.0);
    ClosedLoopSimulator simulator = makeSimulator(config.plant, config);
    const SimulationResult result = simulator.run();

    EXPECT_EQ(result.samples.size(), 200u);
    EXPECT_EQ(result.terminationReason, "fixed_steps");
    EXPECT_FALSE(result.stoppedByTolerance);
    EXPECT_NEAR(result.duration, 200.0, 1e-12);
    EXPECT_NEAR(result.metrics.finalOutput, 2.0, 0.02);
    EXPECT_TRUE(result.metrics.settled);
    EXPECT_EQ(result.samples.front().index, 1);
    EXPECT_EQ(result.samples.back().index, 200);
}

TEST(SimulationTest, ModeBStopsAfterToleranceConfirmation) {
    const SimulationConfig config = makeConfig(
        PlantKind::LinearSecondOrder, 2.0, 1.0, SimulationMode::UntilSettled);
    ClosedLoopSimulator simulator = makeSimulator(config.plant, config);
    const SimulationResult result = simulator.run();

    EXPECT_TRUE(result.stoppedByTolerance);
    EXPECT_EQ(result.terminationReason, "tolerance_reached");
    EXPECT_LT(result.samples.size(), 4000u);
    ASSERT_GE(result.samples.size(), 5u);
    for (std::size_t i = result.samples.size() - 5; i < result.samples.size(); ++i) {
        EXPECT_LE(std::abs(result.samples[i].error), config.epsilon);
    }
}

TEST(SimulationTest, ModeBWorksForFrictionPlant) {
    const SimulationConfig config = makeConfig(
        PlantKind::Friction, 1.5, 1.0, SimulationMode::UntilSettled);
    ClosedLoopSimulator simulator = makeSimulator(config.plant, config);
    const SimulationResult result = simulator.run();

    EXPECT_TRUE(result.stoppedByTolerance);
    EXPECT_NEAR(result.metrics.finalOutput, 1.5, 0.02);
}

TEST(SimulationTest, ModeBWorksForOdePlant) {
    SimulationConfig config = makeConfig(
        PlantKind::FirstOrderOde, 2.0, 0.1, SimulationMode::UntilSettled);
    config.maxSteps = 8000;
    ClosedLoopSimulator simulator = makeSimulator(config.plant, config);
    const SimulationResult result = simulator.run();

    EXPECT_TRUE(result.stoppedByTolerance);
    EXPECT_EQ(result.terminationReason, "tolerance_reached");
    EXPECT_NEAR(result.metrics.finalOutput, 2.0, 0.02);
    EXPECT_GE(result.duration, 0.5);
}

TEST(SimulationTest, ModeBHonoursMaxSteps) {
    SimulationConfig config = makeConfig(
        PlantKind::LinearSecondOrder, 2.0, 1.0, SimulationMode::UntilSettled);
    config.maxSteps = 25;
    config.controller.gains = {0.0, 0.0, 0.0};
    config.controller.limits = {0.0, 10.0};
    ClosedLoopSimulator simulator = makeSimulator(config.plant, config);
    const SimulationResult result = simulator.run();

    EXPECT_FALSE(result.stoppedByTolerance);
    EXPECT_EQ(result.terminationReason, "max_steps_reached");
    EXPECT_EQ(result.samples.size(), 25u);
    EXPECT_NEAR(result.metrics.finalOutput, 0.0, 1e-12);
}

TEST(SimulationTest, RepeatedRunStartsFromZeroState) {
    const SimulationConfig config = makeConfig(
        PlantKind::Friction, 1.5, 1.0);
    ClosedLoopSimulator simulator = makeSimulator(config.plant, config);
    const SimulationResult first = simulator.run();
    const SimulationResult second = simulator.run();

    ASSERT_EQ(first.samples.size(), second.samples.size());
    for (std::size_t i = 0; i < first.samples.size(); ++i) {
        EXPECT_DOUBLE_EQ(first.samples[i].output, second.samples[i].output);
        EXPECT_DOUBLE_EQ(first.samples[i].control, second.samples[i].control);
    }
    EXPECT_DOUBLE_EQ(first.metrics.iae, second.metrics.iae);
}

TEST(SimulationTest, RejectsNullPlant) {
    SimulationConfig config = makeConfig(
        PlantKind::LinearSecondOrder, 1.0, 1.0);
    EXPECT_THROW(ClosedLoopSimulator(nullptr, config), std::invalid_argument);
}

TEST(SimulationTest, RejectsMismatchedSampleTime) {
    SimulationConfig config = makeConfig(
        PlantKind::LinearSecondOrder, 1.0, 2.0);
    EXPECT_THROW({
        auto plant = createPlant(PlantKind::LinearSecondOrder, 1.0);
        ClosedLoopSimulator simulator(std::move(plant), config);
    }, std::invalid_argument);
}

TEST(SimulationTest, RejectsInvalidConfiguration) {
    SimulationConfig config = makeConfig(
        PlantKind::LinearSecondOrder, 1.0, 1.0);

    SimulationConfig bad = config;
    bad.steps = 0;
    EXPECT_THROW(makeSimulator(PlantKind::LinearSecondOrder, bad),
                 std::invalid_argument);

    bad = config;
    bad.setpoint = std::numeric_limits<double>::infinity();
    EXPECT_THROW(makeSimulator(PlantKind::LinearSecondOrder, bad),
                 std::invalid_argument);

    bad = config;
    bad.mode = SimulationMode::UntilSettled;
    bad.epsilon = 0.0;
    EXPECT_THROW(makeSimulator(PlantKind::LinearSecondOrder, bad),
                 std::invalid_argument);

    bad = config;
    bad.mode = SimulationMode::UntilSettled;
    bad.settleHold = 0;
    EXPECT_THROW(makeSimulator(PlantKind::LinearSecondOrder, bad),
                 std::invalid_argument);

    bad = config;
    bad.mode = SimulationMode::UntilSettled;
    bad.maxSteps = 0;
    EXPECT_THROW(makeSimulator(PlantKind::LinearSecondOrder, bad),
                 std::invalid_argument);
}

}  // namespace
