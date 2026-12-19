#include "simulator.h"
#include "model.h"
#include "pid_controller.h"
#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>
#include <tuple>

// ============ TEST_P: сходимость DelayModel на проверенных параметрах ============
class SimulatorConvergenceTest
    : public ::testing::TestWithParam<std::tuple<double, double, int, double, double>> {
};

TEST_P(SimulatorConvergenceTest, ConvergesToSetpoint) {
    const auto [a, b, delay, kp, ki] = GetParam();
    const DelayModel model(a, b, delay);
    PIDController pid({ kp, ki, 0.0, -100.0, 100.0 });

    SimulationConfig cfg;
    cfg.maxSteps = 500;
    cfg.setpoint = 1.0;
    cfg.initialValue = 0.0;
    cfg.dt = 1.0;

    const auto result = Simulator{}.run(model, pid, cfg);
    ASSERT_GE(result.points.size(), 2u);
    EXPECT_NEAR(result.points.back().output, 1.0, 0.1);
}

INSTANTIATE_TEST_SUITE_P(
    DelayModelConvergence,
    SimulatorConvergenceTest,
    ::testing::Values(
        // Проверенные устойчивые комбинации
        std::make_tuple(0.5, 0.5, 1, 0.5, 0.5),
        std::make_tuple(0.4, 0.4, 1, 0.5, 0.5)
    )
);

// ============ Обычные тесты ============
TEST(SimulatorTest, FixedModeReturnsRequestedNumberOfSamples) {
    const DelayModel model(0.8, 0.5, 2);
    PIDController pid({ 1.0, 0.5, 0.0, -100.0, 100.0 });

    SimulationConfig cfg;
    cfg.maxSteps = 20;
    cfg.setpoint = 1.0;
    cfg.stopOnError = false;

    const auto result = Simulator{}.run(model, pid, cfg);
    EXPECT_EQ(result.points.size(), 21u);
    EXPECT_EQ(result.points.back().tau, 20);
}

TEST(SimulatorTest, ToleranceModeStopsWhenErrorIsSmall) {
    const DelayModel model(0.5, 0.5, 1);
    PIDController pid({ 0.5, 0.5, 0.0, -100.0, 100.0 });

    SimulationConfig cfg;
    cfg.maxSteps = 500;
    cfg.setpoint = 1.0;
    cfg.dt = 1.0;
    cfg.stopOnError = true;
    cfg.errorTolerance = 0.01;
    cfg.consecutiveSteps = 3;

    const auto result = Simulator{}.run(model, pid, cfg);
    EXPECT_LT(result.points.size(), 501u);
    EXPECT_LE(std::abs(result.points.back().error), 0.01);
}

TEST(SimulatorTest, RejectsInvalidConfiguration) {
    const DelayModel model(0.8, 0.5, 2);
    PIDController pid({ 1.0, 0.5, 0.0, -100.0, 100.0 });

    SimulationConfig cfg;
    cfg.maxSteps = 0;
    EXPECT_THROW(Simulator{}.run(model, pid, cfg), std::invalid_argument);

    cfg.maxSteps = 10;
    cfg.dt = 0.0;
    EXPECT_THROW(Simulator{}.run(model, pid, cfg), std::invalid_argument);
}