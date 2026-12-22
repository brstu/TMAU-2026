#include "pid_controller.h"
#include "model.h"
#include "simulator.h"
#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>
#include <vector>

TEST(PidControllerTest, PositiveErrorProducesPositiveControl) {
    PidController pid({2.0, 0.0, 0.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 5.0, 1.0), 10.0);
}
TEST(PidControllerTest, OutputIsLimitedByActuator) {
    PidController pid({10.0, 0.0, 0.0, 0.0, 50.0});
    EXPECT_DOUBLE_EQ(pid.calculate(100.0, 0.0, 1.0), 50.0);
}
TEST(PidControllerTest, IntegralPartAccumulatesError) {
    PidController pid({0.0, 1.0, 0.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 0.0, 0.5), 1.0);
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 0.0, 0.5), 2.0);
}
TEST(PidControllerTest, DerivativePartRespondsToErrorChange) {
    PidController pid({0.0, 0.0, 1.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.0, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 0.0, 1.0), 0.0);
}
TEST(PidControllerTest, ResetClearsControllerState) {
    PidController pid({0.0, 1.0, 0.0, 0.0, 100.0});
    pid.calculate(2.0, 0.0, 1.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 0.0, 1.0), 2.0);
}
TEST(PidControllerTest, RejectsInvalidParameters) {
    EXPECT_THROW(PidController({-1.0, 0.0, 0.0, 0.0, 100.0}), std::invalid_argument);
}
TEST(PidControllerTest, RejectsNonPositiveTimeStep) {
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0});
    EXPECT_THROW(pid.calculate(1.0, 0.0, 0.0), std::invalid_argument);
}
TEST(LinearModel12Test, AppliesDelayedControl) {
    LinearModel12 model(0.5, 2.0, 1);
    EXPECT_DOUBLE_EQ(model.nextStep(1, {1.0, 1.0}, {3.0, 0.0}, 1.0), 6.5);
}
TEST(NonlinearModel26Test, EvaluatesPolynomial) {
    NonlinearModel26 model(0.1, 0.2, 0.5);
    EXPECT_NEAR(model.nextStep(1, {1.0, 2.0}, {0.0, 2.0}, 1.0), 2.6, 1e-12);
}
TEST(DifferentialModel310Test, PerformsEulerStep) {
    DifferentialModel310 model(0.5, 0.2);
    EXPECT_NEAR(model.nextStep(0, {2.0}, {0.4}, 0.1), 1.96, 1e-12);
}
TEST(SimulatorTest, FixedModeReturnsRequestedNumberOfSamples) {
    LinearModel12 model(0.8, 0.2, 1);
    PidController pid({1.0, 0.1, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.steps = 20;
    options.setpoint = 10.0;
    const auto samples = Simulator().run(model, pid, options);
    EXPECT_EQ(samples.size(), 21U);
}
TEST(SimulatorTest, ToleranceModeStopsWhenErrorIsSmall) {
    DifferentialModel310 model(1.0, 0.0);
    PidController pid({5.0, 1.0, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.stopOnTolerance = true;
    options.setpoint = 1.0;
    options.dt = 0.1;
    options.tolerance = 0.05;
    options.maximumSteps = 1000;
    const auto samples = Simulator().run(model, pid, options);
    ASSERT_FALSE(samples.empty());
    EXPECT_LE(std::abs(samples.back().error), options.tolerance);
}
TEST(SimulatorTest, RejectsInvalidStep) {
    DifferentialModel310 model(1.0, 0.0);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.dt = 0.0;
    EXPECT_THROW(Simulator().run(model, pid, options), std::invalid_argument);
}
